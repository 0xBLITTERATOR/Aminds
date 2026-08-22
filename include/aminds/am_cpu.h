/*
 * am_cpu.h
 *
 * CPU subsystem boundary. R0002 - Machine Skeleton established this as
 * an architectural placeholder. R0003 - CPU Reset Sequence gives it its
 * first real state (the MC68000 register file) and its first real,
 * historically-grounded behavior: the documented MC68000 RESET
 * exception sequence (see
 * releases/R0003_CPU_Reset_Sequence/specs/reset_exception_sequence.md).
 *
 * Per the Manifest's State Ownership Principle (Sec 15.6), am_cpu_t is
 * the sole owner of CPU registers, program counter and status
 * register - nothing outside this module may read or write them
 * directly.
 */
#ifndef AMINDS_AM_CPU_H
#define AMINDS_AM_CPU_H

#include <stddef.h>
#include <stdint.h>
#include "aminds/am_status.h"
#include "aminds/am_memory.h"

/*
 * Status Register bit layout (Motorola MC68000 Programmer's Reference
 * Manual). Defined as masks over a plain uint16_t, not C bitfields:
 * bitfield layout/ordering is implementation-defined by the C standard,
 * which would violate this project's determinism/reproducibility
 * requirement (Manifest Sec 4.4) on a preservation project.
 *
 * CCR bit masks below cover N/Z/V/C/X. X (bit 4) was deliberately left
 * undefined through R0003-R0009 (Manifest Sec 4.6 - avoid speculative
 * constants ahead of need): no instruction decoded in those Releases
 * read or wrote it. R0010 - CPU Arithmetic is the Release that finally
 * does: ADD.L Dn,Dn is the project's first instruction with real,
 * data-dependent carry-out, and the MC68000 defines X as set/cleared
 * identically to C on every ADD (Motorola MC68000 Family Programmer's
 * Reference Manual). See
 * releases/R0010_CPU_Add_Long/specs/add_semantics.md.
 */
#define AM_CPU_SR_TRACE      ((uint16_t)0x8000u)
#define AM_CPU_SR_SUPERVISOR ((uint16_t)0x2000u)
#define AM_CPU_SR_IPL_MASK   ((uint16_t)0x0700u)
#define AM_CPU_SR_IPL_SHIFT  8
#define AM_CPU_SR_X ((uint16_t)0x0010u)
#define AM_CPU_SR_N ((uint16_t)0x0008u)
#define AM_CPU_SR_Z ((uint16_t)0x0004u)
#define AM_CPU_SR_V ((uint16_t)0x0002u)
#define AM_CPU_SR_C ((uint16_t)0x0001u)

/*
 * Opcode encoding for the No Operation instruction (Motorola MC68000
 * Family Programmer's Reference Manual): 0100 1110 0111 0001. NOP has
 * no operands, no extension words, and affects no register, flag, or
 * memory location - it exists purely to consume one instruction cycle.
 * Public (not a local constant in am_cpu.c) so a future Release adding
 * a second opcode has a visible naming convention to follow.
 */
#define AM_CPU_OPCODE_NOP ((uint16_t)0x4E71u)

/*
 * MOVEQ (Move Quick) mask/match pair (Motorola MC68000 Family
 * Programmer's Reference Manual): encoding 0111 rrr0 dddddddd, where
 * rrr (bits 11-9) selects the destination data register and
 * dddddddd (bits 7-0) is an 8-bit two's-complement immediate,
 * sign-extended to 32 bits and written to that register. Bit 8 must
 * be 0 for a valid MOVEQ - within the 0111 top-nibble opcode space,
 * bit8=1 forms are reserved/undefined on real MC68000 hardware, so
 * AM_CPU_OPCODE_MOVEQ_MASK deliberately includes bit 8: an opcode with
 * bit8=1 must NOT match here (see specs/moveq_semantics.md under
 * releases/R0005_CPU_Instruction_Decoding/ and the dedicated
 * regression test in tests/machine/test_cpu_moveq.c).
 *
 * Register number and immediate are not given their own named
 * constants: both are single-use, extracted inline where MOVEQ is
 * decoded, and self-documented by a comment citing this encoding.
 */
#define AM_CPU_OPCODE_MOVEQ_MASK  ((uint16_t)0xF100u)
#define AM_CPU_OPCODE_MOVEQ_MATCH ((uint16_t)0x7000u)

/*
 * CLR.L Dn, NOT.L Dn, SWAP Dn (Motorola MC68000 Family Programmer's
 * Reference Manual). All three share the same mask shape: every bit
 * fixed except the 3-bit register field (bits 2-0) - the tightest
 * possible wildcard, one step narrower than MOVEQ's combined
 * register+immediate field, because this Release's scope is Dn-direct
 * only (no memory-addressing forms) and, for CLR/NOT, .L (long, full
 * 32-bit register) only - see
 * releases/R0006_CPU_Register_Direct_Instructions/specs/register_only_l_only_scope.md
 * for why .B/.W are deliberately deferred. SWAP has no size field at
 * all: it is architecturally a single form.
 *
 * Encodings (high confidence from established MC68000 opcode-map
 * knowledge, cross-checked internally via the CLR byte/word/long
 * progression - see specs/clr_semantics.md and specs/not_semantics.md
 * for the full derivation - but not re-verified against a single
 * primary-source live fetch this Release, same disclosure norm as
 * NOP's unconfirmed bus-cycle breakdown in R0004):
 *   CLR.L Dn:  0100 0010 10 000 rrr
 *   NOT.L Dn:  0100 0110 10 000 rrr
 *   SWAP  Dn:  0100 1000 01 000 rrr
 */
#define AM_CPU_OPCODE_CLR_L_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_L_MATCH ((uint16_t)0x4280u)
#define AM_CPU_OPCODE_NOT_L_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_L_MATCH ((uint16_t)0x4680u)
#define AM_CPU_OPCODE_SWAP_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SWAP_MATCH  ((uint16_t)0x4840u)

/*
 * CLR.B Dn, CLR.W Dn, NOT.B Dn, NOT.W Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0006's own byte/word second wave,
 * register-direct only (memory-destination forms remain out of scope
 * until CLR/NOT gain their own `<ea>` phase, mirroring the ADD/SUB
 * mnemonic-by-mnemonic progression this milestone follows). Same
 * tightest-wildcard MASK shape (`0xFFF8`) as R0006's own `.L` forms -
 * only the size field (bits 7-6) changes: `00`=byte, `01`=word (vs
 * `10`=long). `AM_CPU_OPCODE_CLR_B_MATCH = 0x4200`,
 * `AM_CPU_OPCODE_CLR_W_MATCH = 0x4240` (both from R0006's own
 * `0x4280`). `AM_CPU_OPCODE_NOT_B_MATCH = 0x4600`,
 * `AM_CPU_OPCODE_NOT_W_MATCH = 0x4640` (both from R0006's own
 * `0x4680`). Verified via direct bit construction against the
 * Motorola CLR/NOT opcode map (`0100 0010 SS mmmrrr` / `0100 0110 SS
 * mmmrrr`), the same `SS` size-field position MOVE's own R0009 and
 * ADD's own R0013 already established the `+0x40`-per-step arithmetic
 * for.
 *
 * Approved by the 2026-08-14 architecture review (see
 * `aminds_dev_process.md`) as ordinary register-direct ISA breadth -
 * reclassified from the review's own original "architectural debt"
 * framing, since this simply completes CLR/NOT's own size coverage
 * using the identical two-sided partial-width idiom MOVE.B/W Dn,Dn
 * (R0009) and ADD.B/W Dn,Dn (R0013) already established: the
 * destination register's own upper bits are preserved unchanged, only
 * the low byte/word is computed and written back.
 *
 * CLR's own result is a fixed literal zero regardless of width, so
 * N/Z are computed identically to the `.L` form at every size (a
 * sign-extended zero is still zero) - no width-specific sign-extension
 * logic is needed, unlike NOT.
 *
 * NOT's own byte/word forms need genuine narrow bitwise complement
 * plus sign-extension for N, mirroring ADD.B/W Dn,Dn's own established
 * idiom: `byte_result = (uint8_t)(~(Dn & 0xFF))`, then
 * `set_nz_flags(cpu, (uint32_t)(int32_t)(int8_t)byte_result)`.
 *
 * CCR: V and C unconditionally cleared at every size (same as `.L`,
 * R0006's own finding); X unaffected.
 *
 * PC advancement: pc += 2 at both sizes (opcode word only, same as
 * `.L` - no extension words at any size for either mnemonic, since
 * register-direct addressing needs none).
 *
 * No adjacency hazard: re-confirmed against CLR.L/NOT.L/SWAP (different
 * size field) and each other (different top nibble, `0100 0010` vs
 * `0100 0110`).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 103rd
 * consecutive Release. See
 * releases/R0104_CPU_Clr_Not_Byte_Word/specs/clr_not_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CLR_B_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_B_MATCH ((uint16_t)0x4200u)
#define AM_CPU_OPCODE_CLR_W_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_W_MATCH ((uint16_t)0x4240u)
#define AM_CPU_OPCODE_NOT_B_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_B_MATCH ((uint16_t)0x4600u)
#define AM_CPU_OPCODE_NOT_W_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_W_MATCH ((uint16_t)0x4640u)

/*
 * CLR.B/.W/.L <ea>, NOT.B/.W/.L <ea> - Memory addressing forms
 * (Motorola MC68000 Family Programmer's Reference Manual): R0264.
 * Closes CLR's/NOT's own long-standing Dn-only gap (R0006/R0104) -
 * real hardware supports the full data-alterable `<ea>` set for both:
 * (An), (An)+, -(An), (d16,An), (d8,An,Xn), (xxx).W, (xxx).L (An-direct
 * and PC-relative/immediate are NOT legal destinations for either
 * mnemonic on real hardware, matching every other data-alterable
 * single-operand mnemonic already in this codebase, e.g. TST's own Dn
 * form, ASL/ASR/etc's own Dn forms).
 *
 * Encoding: CLR/NOT are pure single-operand instructions - unlike
 * MOVEA/ADDA/SUBA/CMPA (R0261-R0263), there is no separate source
 * register field anywhere in the opcode. The already-existing Dn-form
 * MATCH values (`0x4200`/`0x4240`/`0x4280` for CLR.B/W/L, `0x4600`/
 * `0x4640`/`0x4680` for NOT.B/W/L) already fix mode=000 in bits 5-3;
 * substituting the SAME +0x008-per-mode offset ladder R0261's own
 * MOVEA first established (mode field occupies the identical bit
 * position, bits 5-3, in both instruction shapes) gives every memory
 * form directly: AI=+0x10, PI=+0x18, PD=+0x20, DI=+0x28, IX=+0x30,
 * then mode=111: AW=+0x38, AL=+0x39. MASK=0xFFF8 for the five
 * register-bearing forms; MASK=0xFFFF for AW/AL, matching PEA's own
 * R0021 precedent (no separate register field survives once mode=111
 * and the sub-mode is fixed - there is nothing else in the opcode for
 * a narrower mask to preserve, unlike MOVEA's own `0xF1FF`, which
 * still preserves a destination-An field elsewhere in the opcode).
 *
 *   CLR.B (An): MASK 0xFFF8, MATCH 0x4210   NOT.B (An): MASK 0xFFF8, MATCH 0x4610
 *   (remaining six forms per mnemonic/size use the offset ladder above)
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all forty-two of this
 * Release's own new MATCH values. Found ZERO existing constants or
 * handlers in this range. The `SS=11` sub-range at both mnemonics' own
 * top byte (`0x42C0`-`0x42FF`, `0x46C0`-`0x46FF`) is real hardware's
 * own MOVE-to-SR/reserved territory - already structurally excluded
 * by this Release's own MASK fixing the SS field to `00`/`01`/`10`.
 *
 * CCR: IDENTICAL to the already-implemented Dn forms at every size -
 * confirmed against Musashi's own `clr`/`not` memory-form handlers,
 * not assumed to transfer automatically. CLR: N=0, Z=1, V=0, C=0
 * unconditionally; NOT: N/Z from the complemented result, V=C=0. X
 * unaffected by either mnemonic, at any destination kind.
 *
 * *** ARCHITECTURAL DECISION: CLR's own memory destination performs a
 * genuine (discarded) READ before the WRITE, deviating deliberately
 * from Musashi. *** Musashi's own `clr,N,.,.` memory-form handlers
 * issue a BARE write with no read at all - Musashi is a
 * functional-correctness core and does not model this. Real MC68000
 * silicon DOES perform a read cycle before the write for CLR's own
 * memory (not Dn) destination - a well-documented microcode quirk (the
 * same modify-cycle sequence is reused across every single-operand
 * instruction in this family, and CLR simply never uses the read
 * result). This has genuine historical significance for Amiga
 * preservation specifically: clearing a memory-mapped hardware
 * register with CLR can trigger that register's own read side effects,
 * a real, documented gotcha for 68000 systems programming. Given the
 * Manifest's own "Historical Accuracy Over Convenience" priority (Sec
 * 4.2) and the Motorola manual's own status as Authorized Technical
 * Ground Truth (Sec 4.3.1, outranking Musashi, which is an approved
 * secondary cross-check reference only), this Release's own CLR memory
 * handlers deliberately issue a read (via the same `am_memory_read8/
 * 16/32` already used for the address computation itself, discarding
 * the value) before the write - reusing the SAME "cpu completely
 * untouched on read failure" convention every other read-modify-write
 * handler in this file already follows. CLR's own Dn form is
 * correctly NOT changed to match (register reads have no observable
 * side effect to model, and R0006's own bare-assignment handler
 * already matches Musashi exactly for that case).
 *
 * New mnemonics' own new addressing surface: extends
 * `tests/machine/test_cpu_clr.c`/`test_cpu_not.c` in place.
 *
 * No new ADR. See releases/R0264_CPU_Clr_Not_Address/specs/.
 */
#define AM_CPU_OPCODE_CLR_B_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_B_AI_MATCH ((uint16_t)0x4210u)
#define AM_CPU_OPCODE_CLR_B_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_B_PI_MATCH ((uint16_t)0x4218u)
#define AM_CPU_OPCODE_CLR_B_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_B_PD_MATCH ((uint16_t)0x4220u)
#define AM_CPU_OPCODE_CLR_B_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_B_DI_MATCH ((uint16_t)0x4228u)
#define AM_CPU_OPCODE_CLR_B_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_B_IX_MATCH ((uint16_t)0x4230u)
#define AM_CPU_OPCODE_CLR_B_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CLR_B_AW_MATCH ((uint16_t)0x4238u)
#define AM_CPU_OPCODE_CLR_B_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CLR_B_AL_MATCH ((uint16_t)0x4239u)
#define AM_CPU_OPCODE_CLR_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_W_AI_MATCH ((uint16_t)0x4250u)
#define AM_CPU_OPCODE_CLR_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_W_PI_MATCH ((uint16_t)0x4258u)
#define AM_CPU_OPCODE_CLR_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_W_PD_MATCH ((uint16_t)0x4260u)
#define AM_CPU_OPCODE_CLR_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_W_DI_MATCH ((uint16_t)0x4268u)
#define AM_CPU_OPCODE_CLR_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_W_IX_MATCH ((uint16_t)0x4270u)
#define AM_CPU_OPCODE_CLR_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CLR_W_AW_MATCH ((uint16_t)0x4278u)
#define AM_CPU_OPCODE_CLR_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CLR_W_AL_MATCH ((uint16_t)0x4279u)
#define AM_CPU_OPCODE_CLR_L_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_L_AI_MATCH ((uint16_t)0x4290u)
#define AM_CPU_OPCODE_CLR_L_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_L_PI_MATCH ((uint16_t)0x4298u)
#define AM_CPU_OPCODE_CLR_L_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_L_PD_MATCH ((uint16_t)0x42A0u)
#define AM_CPU_OPCODE_CLR_L_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_L_DI_MATCH ((uint16_t)0x42A8u)
#define AM_CPU_OPCODE_CLR_L_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CLR_L_IX_MATCH ((uint16_t)0x42B0u)
#define AM_CPU_OPCODE_CLR_L_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CLR_L_AW_MATCH ((uint16_t)0x42B8u)
#define AM_CPU_OPCODE_CLR_L_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CLR_L_AL_MATCH ((uint16_t)0x42B9u)
#define AM_CPU_OPCODE_NOT_B_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_B_AI_MATCH ((uint16_t)0x4610u)
#define AM_CPU_OPCODE_NOT_B_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_B_PI_MATCH ((uint16_t)0x4618u)
#define AM_CPU_OPCODE_NOT_B_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_B_PD_MATCH ((uint16_t)0x4620u)
#define AM_CPU_OPCODE_NOT_B_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_B_DI_MATCH ((uint16_t)0x4628u)
#define AM_CPU_OPCODE_NOT_B_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_B_IX_MATCH ((uint16_t)0x4630u)
#define AM_CPU_OPCODE_NOT_B_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NOT_B_AW_MATCH ((uint16_t)0x4638u)
#define AM_CPU_OPCODE_NOT_B_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NOT_B_AL_MATCH ((uint16_t)0x4639u)
#define AM_CPU_OPCODE_NOT_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_W_AI_MATCH ((uint16_t)0x4650u)
#define AM_CPU_OPCODE_NOT_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_W_PI_MATCH ((uint16_t)0x4658u)
#define AM_CPU_OPCODE_NOT_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_W_PD_MATCH ((uint16_t)0x4660u)
#define AM_CPU_OPCODE_NOT_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_W_DI_MATCH ((uint16_t)0x4668u)
#define AM_CPU_OPCODE_NOT_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_W_IX_MATCH ((uint16_t)0x4670u)
#define AM_CPU_OPCODE_NOT_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NOT_W_AW_MATCH ((uint16_t)0x4678u)
#define AM_CPU_OPCODE_NOT_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NOT_W_AL_MATCH ((uint16_t)0x4679u)
#define AM_CPU_OPCODE_NOT_L_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_L_AI_MATCH ((uint16_t)0x4690u)
#define AM_CPU_OPCODE_NOT_L_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_L_PI_MATCH ((uint16_t)0x4698u)
#define AM_CPU_OPCODE_NOT_L_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_L_PD_MATCH ((uint16_t)0x46A0u)
#define AM_CPU_OPCODE_NOT_L_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_L_DI_MATCH ((uint16_t)0x46A8u)
#define AM_CPU_OPCODE_NOT_L_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NOT_L_IX_MATCH ((uint16_t)0x46B0u)
#define AM_CPU_OPCODE_NOT_L_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NOT_L_AW_MATCH ((uint16_t)0x46B8u)
#define AM_CPU_OPCODE_NOT_L_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NOT_L_AL_MATCH ((uint16_t)0x46B9u)

/*
 * NEG.B/.W/.L Dn AND all seven data-alterable `<ea>` memory forms
 * (Motorola MC68000 Family Programmer's Reference Manual): R0290, the
 * next standing candidate off CPU_MILESTONE_STATE.md's own list after
 * R0289's LINK/UNLK closed the Program Control family. NEG occupies
 * the genuinely untouched `0100 010 0` row of the same single-operand
 * top-nibble family CLR (`0100 001 0`, R0006/R0104/R0264) and NOT
 * (`0100 011 0`, same three Releases) already fully occupy - NEGX
 * (`0100 000 0`) remains the only sibling in this four-slot family
 * still unimplemented. Derived by direct bit-position cross-check
 * against CLR's/NOT's own already-frozen constants (`AM_CPU_OPCODE_
 * CLR_B_MASK`=`0x4200`, `AM_CPU_OPCODE_NOT_B_MASK`=`0x4600`): NEG's
 * own base is `0x4400` (byte), `+0x40` per size step exactly like
 * every prior byte/word/long family in this codebase (`0x4440`=word,
 * `0x4480`=long), then the identical per-addressing-mode `+0x10`
 * ladder R0264's own CLR/NOT memory forms already established
 * (`+0x10`=AI, `+0x18`=PI, `+0x20`=PD, `+0x28`=DI, `+0x30`=IX,
 * `+0x38`=AW, `+0x39`=AL - AW/AL alone use the tighter `0xFFFF` mask,
 * having no free register field). Batched as ALL 24 forms (Dn + seven
 * memory forms, three sizes) in one Release, following R0264's own
 * precedent of bundling CLR's/NOT's entire memory-form wave at once
 * rather than one addressing mode per Release, per the CPU Release
 * Optimization Protocol's own "batch aggressively when a pattern is
 * proven" clause - this exact 24-slot shape has now been built twice
 * before (CLR, NOT), so a third solo mnemonic reusing it needs no
 * incremental caution.
 *
 * No adjacency hazard: NEG's own size field only ever encodes `00`
 * (byte), `01` (word), `10` (long) - the fourth value, `11`, in this
 * exact opcode row (`0x44C0`-`0x44FF`) already belongs to `MOVE
 * <ea>,CCR` (R0284), confirmed by direct inspection of that block's
 * own doc comment above - a clean, already-verified non-collision,
 * not a new one this Release discovers.
 *
 * CCR formula: genuinely new territory for this single-operand family
 * (CLR/NOT/SWAP/EXT all either force a fixed result or leave V/C/X
 * unconditionally cleared/unaffected) - NEG is architecturally a
 * subtraction from a fixed zero minuend, so it reuses SUB's own
 * already-proven borrow/overflow formula verbatim with the minuend
 * fixed at 0 (`handle_sub_b_dn_dn`/`handle_sub_l_dn_dn`, R0011/R0014):
 * `is_borrow = (0 < operand)`, i.e. true whenever operand is nonzero;
 * `is_overflow = (operand & result & sign_bit) != 0`, true only when
 * operand is exactly the width's own most-negative value (`0x80`/
 * `0x8000`/`0x80000000`), since negating that value cannot be
 * represented; `X` is set identically to `C` (`X: Set to the value of
 * C` per the Motorola manual), the first time this exact "clean
 * memory-form write, real borrow/overflow, X mirrors C" combination
 * has been needed since SUB's own Dn,Dn forms - unlike CMPM.B/W/L
 * (R0287), which reused CMP's flag formula but never wrote back a
 * result, NEG both reuses SUB's flag formula AND performs a genuine
 * read-modify-write, memory-form included.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged - twenty-
 * four more table rows. Combining R0264's own proven clean-write
 * memory-form template with SUB's own already-proven flag formula is
 * a data-flow detail, not a new architectural mechanism, the same
 * reasoning class CMPM's own R0287 and every `.B`/`.W` second-wave
 * Release in this milestone already established.
 */
#define AM_CPU_OPCODE_NEG_B_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_B_MATCH ((uint16_t)0x4400u)
#define AM_CPU_OPCODE_NEG_W_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_W_MATCH ((uint16_t)0x4440u)
#define AM_CPU_OPCODE_NEG_L_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_L_MATCH ((uint16_t)0x4480u)

#define AM_CPU_OPCODE_NEG_B_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_B_AI_MATCH ((uint16_t)0x4410u)
#define AM_CPU_OPCODE_NEG_B_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_B_PI_MATCH ((uint16_t)0x4418u)
#define AM_CPU_OPCODE_NEG_B_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_B_PD_MATCH ((uint16_t)0x4420u)
#define AM_CPU_OPCODE_NEG_B_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_B_DI_MATCH ((uint16_t)0x4428u)
#define AM_CPU_OPCODE_NEG_B_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_B_IX_MATCH ((uint16_t)0x4430u)
#define AM_CPU_OPCODE_NEG_B_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEG_B_AW_MATCH ((uint16_t)0x4438u)
#define AM_CPU_OPCODE_NEG_B_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEG_B_AL_MATCH ((uint16_t)0x4439u)

#define AM_CPU_OPCODE_NEG_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_W_AI_MATCH ((uint16_t)0x4450u)
#define AM_CPU_OPCODE_NEG_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_W_PI_MATCH ((uint16_t)0x4458u)
#define AM_CPU_OPCODE_NEG_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_W_PD_MATCH ((uint16_t)0x4460u)
#define AM_CPU_OPCODE_NEG_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_W_DI_MATCH ((uint16_t)0x4468u)
#define AM_CPU_OPCODE_NEG_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_W_IX_MATCH ((uint16_t)0x4470u)
#define AM_CPU_OPCODE_NEG_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEG_W_AW_MATCH ((uint16_t)0x4478u)
#define AM_CPU_OPCODE_NEG_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEG_W_AL_MATCH ((uint16_t)0x4479u)

#define AM_CPU_OPCODE_NEG_L_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_L_AI_MATCH ((uint16_t)0x4490u)
#define AM_CPU_OPCODE_NEG_L_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_L_PI_MATCH ((uint16_t)0x4498u)
#define AM_CPU_OPCODE_NEG_L_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_L_PD_MATCH ((uint16_t)0x44A0u)
#define AM_CPU_OPCODE_NEG_L_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_L_DI_MATCH ((uint16_t)0x44A8u)
#define AM_CPU_OPCODE_NEG_L_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEG_L_IX_MATCH ((uint16_t)0x44B0u)
#define AM_CPU_OPCODE_NEG_L_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEG_L_AW_MATCH ((uint16_t)0x44B8u)
#define AM_CPU_OPCODE_NEG_L_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEG_L_AL_MATCH ((uint16_t)0x44B9u)

/*
 * NEGX.B/.W/.L Dn AND all seven data-alterable `<ea>` memory forms
 * (Motorola MC68000 Family Programmer's Reference Manual): R0291, the
 * fourth and final sibling in the `0100 0dd0` single-operand family
 * (`dd`=`00`) - CLR (`01`), NEG (`10`), NOT (`11`) are already fully
 * occupied; this row (`0x4000`-`0x40BF`) was confirmed genuinely
 * unclaimed by a proactive grep before any code was written (its own
 * size=`11` slot, `0x40C0`-`0x40FF`, already belongs to `MOVE SR,<ea>`,
 * R0286, the same non-collision shape NEG's own row already
 * demonstrated against `MOVE <ea>,CCR`). Same `+0x40`-per-size,
 * `+0x10`-per-addressing-mode ladder as CLR/NEG/NOT, base `0x4000`.
 *
 * NEGX is architecturally distinct from NEG in one specific way: it
 * consumes the INCOMING X flag as a genuine input to its own
 * computation (`result = 0 - operand - X`), not merely mirroring C on
 * output - the first "extend" instruction in this codebase, the same
 * family ADDX/SUBX/ABCD/SBCD/NBCD all belong to. R0290's own Gate 0
 * deliberately deferred NEGX to this dedicated Release rather than
 * bundling it with NEG, precisely so this new mechanism could be
 * given its own explicit derivation rather than being absorbed as
 * an afterthought into an otherwise purely mechanical batching
 * Release.
 *
 * CCR formula (Motorola manual, verified against the known "extended
 * arithmetic" convention every 68000-family implementation shares):
 * `is_borrow = (operand != 0) || (x_in != 0)` - a borrow occurs unless
 * BOTH the operand and the incoming X are zero, since `0 - 0 - 0 = 0`
 * is the only case with no borrow at all; `is_overflow = (operand &
 * result & sign_bit) != 0` - the identical NEG-shaped formula, applied
 * to the X-adjusted result; `C` and `X` both set from `is_borrow`
 * (`X: Set the same as the carry bit`); `N` set unconditionally from
 * the result's own sign bit, exactly like every other flag-setting
 * instruction in this codebase.
 *
 * `Z` is genuinely new territory for this entire codebase: NEGX's own
 * Z is STICKY - "Cleared if the result is nonzero; UNCHANGED
 * otherwise" (Motorola manual, verbatim) - the first flag in this
 * project's history that is ever conditionally left alone rather than
 * unconditionally overwritten from the current result. This exists so
 * that a multi-word (software-extended-precision) NEGX chain across
 * several registers correctly accumulates "was the ENTIRE multi-word
 * result zero" into a single final Z value: each intermediate word
 * clears Z if it is itself nonzero, but a zero intermediate word must
 * NOT force Z back to 1 and erase an earlier word's own nonzero
 * finding. `set_nz_flags` (used by every prior single-operand
 * handler) is deliberately NOT reused here, the same "family has a
 * genuinely different CCR definition, so a dedicated file-local
 * helper is warranted" precedent BTST/BCHG/BCLR/BSET's own R0243 Z
 * definition already established.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged - twenty-
 * four more table rows. A new per-instruction CCR computation (the
 * sticky Z bit) is a data-flow detail local to this one handler
 * family, not a change to the opcode-dispatch architecture itself -
 * the same reasoning class BTST's own R0243 Z redefinition already
 * established for exactly this kind of "new flag rule, same dispatch
 * mechanism" distinction.
 */
#define AM_CPU_OPCODE_NEGX_B_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_B_MATCH ((uint16_t)0x4000u)
#define AM_CPU_OPCODE_NEGX_W_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_W_MATCH ((uint16_t)0x4040u)
#define AM_CPU_OPCODE_NEGX_L_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_L_MATCH ((uint16_t)0x4080u)

#define AM_CPU_OPCODE_NEGX_B_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_B_AI_MATCH ((uint16_t)0x4010u)
#define AM_CPU_OPCODE_NEGX_B_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_B_PI_MATCH ((uint16_t)0x4018u)
#define AM_CPU_OPCODE_NEGX_B_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_B_PD_MATCH ((uint16_t)0x4020u)
#define AM_CPU_OPCODE_NEGX_B_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_B_DI_MATCH ((uint16_t)0x4028u)
#define AM_CPU_OPCODE_NEGX_B_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_B_IX_MATCH ((uint16_t)0x4030u)
#define AM_CPU_OPCODE_NEGX_B_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEGX_B_AW_MATCH ((uint16_t)0x4038u)
#define AM_CPU_OPCODE_NEGX_B_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEGX_B_AL_MATCH ((uint16_t)0x4039u)

#define AM_CPU_OPCODE_NEGX_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_W_AI_MATCH ((uint16_t)0x4050u)
#define AM_CPU_OPCODE_NEGX_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_W_PI_MATCH ((uint16_t)0x4058u)
#define AM_CPU_OPCODE_NEGX_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_W_PD_MATCH ((uint16_t)0x4060u)
#define AM_CPU_OPCODE_NEGX_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_W_DI_MATCH ((uint16_t)0x4068u)
#define AM_CPU_OPCODE_NEGX_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_W_IX_MATCH ((uint16_t)0x4070u)
#define AM_CPU_OPCODE_NEGX_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEGX_W_AW_MATCH ((uint16_t)0x4078u)
#define AM_CPU_OPCODE_NEGX_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEGX_W_AL_MATCH ((uint16_t)0x4079u)

#define AM_CPU_OPCODE_NEGX_L_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_L_AI_MATCH ((uint16_t)0x4090u)
#define AM_CPU_OPCODE_NEGX_L_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_L_PI_MATCH ((uint16_t)0x4098u)
#define AM_CPU_OPCODE_NEGX_L_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_L_PD_MATCH ((uint16_t)0x40A0u)
#define AM_CPU_OPCODE_NEGX_L_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_L_DI_MATCH ((uint16_t)0x40A8u)
#define AM_CPU_OPCODE_NEGX_L_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NEGX_L_IX_MATCH ((uint16_t)0x40B0u)
#define AM_CPU_OPCODE_NEGX_L_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEGX_L_AW_MATCH ((uint16_t)0x40B8u)
#define AM_CPU_OPCODE_NEGX_L_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NEGX_L_AL_MATCH ((uint16_t)0x40B9u)

/*
 * ADDX.B/.W/.L Dy,Dx AND -(Ay),-(Ax); SUBX.B/.W/.L Dy,Dx AND
 * -(Ay),-(Ax) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0292, bundled together following the AND/OR (R0016/R0019)
 * and CLR/NOT precedent of pairing two mnemonics that share an
 * IDENTICAL mechanism (here: extend arithmetic with a sticky Z flag,
 * reusing R0291's own `set_negx_nz_flags` helper verbatim) - unlike
 * NEG/NEGX, which were deliberately split because NEGX introduced a
 * genuinely NEW mechanism, ADDX and SUBX introduce the SAME mechanism
 * as each other (this Release's own genuinely new part, relative to
 * NEGX, is the two-operand/predecrement-pair shape, not a second new
 * flag rule), so no such split is warranted here.
 *
 * Encoding, both mnemonics: `oooo xxx 1 ss 00 R yyy`, where `oooo` =
 * `1101` (ADDX) or `1001` (SUBX), `xxx` = destination register Dx/Ax,
 * `ss` = size, `R` (bit 3) = 0 (Dy,Dx, data-register-direct) or 1
 * (-(Ay),-(Ax), address-register-indirect-with-predecrement), `yyy` =
 * source register Dy/Ay. Cross-checked bit-for-bit against ADD's own
 * already-frozen Dn,Dn constants (`AM_CPU_OPCODE_ADD_B_DN_DN_MATCH`
 * etc. share the identical `oooo xxx 1 ss` prefix shape) and against
 * SUB's own equivalents (top nibble `1001`, confirmed via
 * `AM_CPU_OPCODE_SUB_B_DN_DN_MATCH`'s own already-frozen value).
 *
 * **The R/M bit position (bit 3, NOT bit 5) is the one genuinely
 * load-bearing derivation choice in this Release** - a naive first
 * guess (bit 5, adjacent to the size field) would have placed the
 * predecrement form's own `-(An)` encoding at a bit pattern
 * (`mode=100` in ADD's own general `<ea>` field terms) that DOES
 * collide with the real, already-implemented `ADD.B Dn,-(An)` memory-
 * destination form (`AM_CPU_OPCODE_ADD_B_DN_PD_MATCH = 0xD120`).
 * Deriving from real Motorola opcode tables and confirming directly
 * against `am_cpu.h`'s own already-frozen `ADD_*_DN_PD`/`ADD_*_PD_DN`
 * constants shows the correct position is bit 3: this places ADDX's
 * own predecrement form at the bit pattern corresponding to `mode=001`
 * (An-direct) in ADD's own `<ea>` terms - a mode ALWAYS excluded from
 * ADD's own memory-alterable destination set (An-direct is never a
 * legal write destination), so genuinely never claimed by anything
 * else. Confirmed empirically by a proactive grep across the entire
 * header for `0xD100`/`0xD108`/`0x9100`/`0x9108` (and their `.W`/`.L`
 * counterparts) before any code was written: zero collisions.
 *
 * CCR formula: `result = dst + src + X` (ADDX) or `dst - src - X`
 * (SUBX), reusing ADD's/SUB's own already-proven carry/borrow and
 * overflow formulas verbatim, extended with the `X` term exactly the
 * way R0291's own NEGX extended NEG's formula with it. `X` (output)
 * mirrors `C`. `N` is unconditionally recomputed. `Z` is STICKY,
 * reusing `set_negx_nz_flags` verbatim - R0291's own naming choice
 * ("negx") is now a slight misnomer (this helper is genuinely shared
 * across the entire extend-arithmetic family, not NEGX-specific), but
 * is left unrenamed this Release per the same "don't rename for a
 * future caller until it's ACTUALLY shared" discipline this codebase
 * applies elsewhere - a rename is a trivial follow-up, not a reason to
 * touch R0291's own already-frozen work.
 *
 * Register-commit discipline for the predecrement form deliberately
 * differs from CMPM's own (R0287) partial-commit-per-successful-read
 * choice: ADDX/SUBX -(Ay),-(Ax) commit BOTH address registers only
 * after every fallible step (both reads AND the write) has succeeded,
 * the same full-atomicity discipline every single-operand memory-form
 * handler in this codebase (NOT/CLR/NEG/NEGX) already uses - the
 * deciding factor is that ADDX/SUBX, unlike CMPM, perform a genuine
 * memory WRITE, so leaving a register partially committed ahead of a
 * possible write failure would be a materially larger inconsistency
 * than CMPM's own read-only case ever risked.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged - twelve
 * more table rows. Reusing NEGX's own already-proven sticky-Z helper
 * on top of ADD's/SUB's own already-proven carry/borrow/overflow
 * formulas is a data-flow detail, not a new architectural mechanism.
 */
#define AM_CPU_OPCODE_ADDX_B_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDX_B_MATCH ((uint16_t)0xD100u)
#define AM_CPU_OPCODE_ADDX_W_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDX_W_MATCH ((uint16_t)0xD140u)
#define AM_CPU_OPCODE_ADDX_L_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDX_L_MATCH ((uint16_t)0xD180u)
#define AM_CPU_OPCODE_ADDX_B_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDX_B_PD_MATCH ((uint16_t)0xD108u)
#define AM_CPU_OPCODE_ADDX_W_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDX_W_PD_MATCH ((uint16_t)0xD148u)
#define AM_CPU_OPCODE_ADDX_L_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDX_L_PD_MATCH ((uint16_t)0xD188u)

#define AM_CPU_OPCODE_SUBX_B_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBX_B_MATCH ((uint16_t)0x9100u)
#define AM_CPU_OPCODE_SUBX_W_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBX_W_MATCH ((uint16_t)0x9140u)
#define AM_CPU_OPCODE_SUBX_L_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBX_L_MATCH ((uint16_t)0x9180u)
#define AM_CPU_OPCODE_SUBX_B_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBX_B_PD_MATCH ((uint16_t)0x9108u)
#define AM_CPU_OPCODE_SUBX_W_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBX_W_PD_MATCH ((uint16_t)0x9148u)
#define AM_CPU_OPCODE_SUBX_L_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBX_L_PD_MATCH ((uint16_t)0x9188u)

/*
 * ABCD Dy,Dx AND -(Ay),-(Ax); SBCD Dy,Dx AND -(Ay),-(Ax) (Motorola
 * MC68000 Family Programmer's Reference Manual): R0293, the remaining
 * "extend" family members after R0292's own ADDX/SUBX - genuinely
 * different from binary extend arithmetic (packed BCD decimal
 * correction, not a plain carry chain), so deliberately NOT bundled
 * with R0292 itself, the same "split when a genuinely new mechanism
 * is introduced" reasoning R0290/R0291's own NEG/NEGX split
 * established. Bundled with EACH OTHER, since SBCD introduces no
 * mechanism beyond ABCD's own (mirroring ADDX/SUBX's own pairing).
 * `NBCD` (the single-operand, Dn + seven-memory-form sibling) is
 * deliberately deferred to its own future Release: unlike ABCD/SBCD,
 * NBCD's own opcode (`0x4800`) is ALREADY referenced as a canary-
 * opcode replacement in two pre-existing test files
 * (`test_cpu_instruction_cycle.c`, `test_cpu_exception.c`, flagged
 * explicitly in `CPU_MILESTONE_STATE.md` since R0280), so its own
 * Release needs the "own regression opcode now real" correction this
 * codebase has applied before (R0018, R0280, R0287) - a distinct
 * concern from ABCD/SBCD's own clean encoding space.
 *
 * BCD arithmetic is ALWAYS byte-sized on real MC68000 hardware - no
 * size field exists in either mnemonic's own opcode, unlike every
 * other arithmetic family in this codebase.
 *
 * Encoding, both mnemonics: `oooo xxx 1 0000 R yyy`, where `oooo` =
 * `1100` (ABCD) or `1000` (SBCD) - the SAME top-nibble rows AND
 * (`1100`) and OR (`1000`) already occupy, mirroring exactly how
 * ADDX/SUBX (R0292) occupy ADD's/SUB's own rows. `R` (bit 3) selects
 * `Dy,Dx` (0) or `-(Ay),-(Ax)` (1) - the identical bit-3 R/M position
 * R0292's own Gate 0 derived for ADDX/SUBX, confirmed collision-free
 * here the same way: `AM_CPU_OPCODE_ABCD_PD_MATCH = 0xC108` does NOT
 * collide with the REAL, already-implemented `AND.B Dn,-(An)`
 * (`AM_CPU_OPCODE_AND_B_DN_PD_MATCH = 0xC120`, mode=`100` in AND's
 * own `<ea>` terms), since bit 3 alone (mode=`001`, An-direct) is
 * always excluded from AND's own memory-alterable destination set -
 * the identical non-collision argument R0292's own header comment
 * already established for ADDX vs. ADD, confirmed by a proactive
 * header-wide grep before any code was written.
 *
 * Decimal-correction algorithm (packed BCD, two 4-bit digits per
 * byte), the SAME two-nibble-adjustment shape both mnemonics share,
 * hand-verified against known decimal examples before being trusted
 * (see specs/abcd_sbcd_semantics.md for the full worked traces):
 *
 *   ABCD: ll = (a&0xF)+(b&0xF)+X; if(ll>9){ll-=10;hh+=1;}
 *         hh = (a>>4)+(b>>4)[+1 from ll's own carry];
 *         if(hh>9){hh-=10;carry=1;}else carry=0;
 *         result = (hh<<4)|ll;
 *
 *   SBCD: ll = (a&0xF)-(b&0xF)-X; if(ll<0){ll+=10;hh-=1;}
 *         hh = (a>>4)-(b>>4)[-1 from ll's own borrow];
 *         if(hh<0){hh+=10;borrow=1;}else borrow=0;
 *         result = (hh<<4)|ll;
 *
 * **CCR - a genuinely new resolution question this Release had to
 * make explicitly**: the Motorola manual defines `X`/`Z`/`C` exactly
 * (X mirrors C; Z is sticky, the same rule R0291's own NEGX
 * established; C is set on decimal carry/borrow) but defines BOTH `N`
 * and `V` as "Undefined" - the first genuinely undefined CCR fields
 * this codebase has encountered. Rather than attempt to bit-precisely
 * replicate an unspecified real-silicon quirk with no primary-source-
 * confirmed formula (which would itself be exactly the kind of
 * undocumented-reason "magic" Manifest Sec 7.2 flags), this Release
 * makes a deliberate, DOCUMENTED, deterministic choice: `N` is
 * computed from the result's own sign bit, the same rule every other
 * flag-setting instruction in this codebase already uses (for
 * consistency and reproducibility, not a claim about real hardware);
 * `V` is unconditionally CLEARED (the honest "we do not claim to know
 * the real undefined value" choice, rather than an unverifiable
 * bit-trick). This is this Release's own single most significant
 * judgment call, stated explicitly here rather than silently encoded.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged - four
 * more table rows. A documented resolution of an architecturally
 * undefined field is a data-flow detail local to this one handler
 * family, not a new dispatch mechanism.
 */
#define AM_CPU_OPCODE_ABCD_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ABCD_MATCH   ((uint16_t)0xC100u)
#define AM_CPU_OPCODE_ABCD_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ABCD_PD_MATCH ((uint16_t)0xC108u)

/*
 * EXG Dx,Dy / EXG Ax,Ay / EXG Dx,Ay (Motorola MC68000 Family
 * Programmer's Reference Manual): R0300. Shares ABCD's own top
 * nibble (`1100`) but occupies a genuinely different, wider opmode
 * field: `1100 xxx 1 ooooo yyy`, a fixed FIVE-bit opmode (bits 7-3,
 * not the 3-bit field AND's own opmode-based dispatch uses) selecting
 * which of the three register-pair forms applies - `01000`=`Dx,Dy`
 * (`0xC140`), `01001`=`Ax,Ay` (`0xC148`), `10001`=`Dx,Ay` (`0xC188`).
 * Cross-checked against three well-known real-hardware opcode values
 * matching this derivation exactly.
 *
 * **No adjacency hazard against AND's own opmode-based reverse
 * forms, verified by the identical bit-field reasoning R0292's own
 * ADDX/ADD non-collision check and R0293's own ABCD/AND non-collision
 * check already established**: in AND's own 3-bit-opmode terms (bits
 * 8-6), all three EXG forms fall into AND's own "reverse" (memory-
 * destination) opmode territory (`100`/`110`), but EXG's own fixed
 * mode-field bits (bits 5-3, always `000` for `Dx,Dy`/`Dx,Ay` or
 * `001` for `Ax,Ay`) correspond to Dn-direct or An-direct in AND's
 * own `<ea>` terms - BOTH permanently excluded from AND's own
 * memory-alterable destination set, the exact same non-collision
 * argument already used twice before in this codebase's own history.
 * Confirmed by a proactive grep across the entire header for all
 * three new MATCH values before any code was written.
 *
 * MASK `0xF1F8` - the same tightest-wildcard shape (`Rx` bits 11-9,
 * `Ry` bits 2-0 both free; everything else, including the full 5-bit
 * opmode, fixed) every other Dn,Dn-shaped family in this codebase
 * already uses.
 *
 * Semantics: a genuine SWAP of the two full 32-bit register values -
 * `Dx,Dy`/`Ax,Ay` swap two same-kind registers; `Dx,Ay` swaps a data
 * register with an address register (the ONLY MC68000 instruction
 * that ever writes a 32-bit data-register-shaped value directly into
 * an address register, or vice versa, without going through any
 * addressing-mode computation at all). EXG affects NO CCR bits
 * whatsoever - re-confirmed via Musashi: not even the "unconditional
 * clear" shape CLR/NOT/NEGX's own memory forms use, genuinely
 * "not affected" across all five flags, the same "computes nothing,
 * moves data only" posture LEA's own R0241 doc comment already
 * established for address computation, now extended to a pure
 * register-to-register data move.
 *
 * `Ax,Ay`/`Dx,Ay` both use `read_address_register`/`write_address_
 * register` (correct usp/ssp aliasing in either privilege mode) for
 * their own An-side operand; `Dx,Dy` and the D-side of `Dx,Ay` use
 * `cpu->d[]` directly. No fallible operation exists anywhere in EXG's
 * own execution - the second instruction in this project's own
 * history (after LEA's own AI form, R0241) where a successful decode
 * can be GUARANTEED never to fail.
 *
 * NO NEW ADR: reuses the dispatch mechanism (ADR-0007) and the
 * already-proven An-register access idioms - three more table rows.
 */
#define AM_CPU_OPCODE_EXG_DD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EXG_DD_MATCH ((uint16_t)0xC140u)
#define AM_CPU_OPCODE_EXG_AA_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EXG_AA_MATCH ((uint16_t)0xC148u)
#define AM_CPU_OPCODE_EXG_DA_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EXG_DA_MATCH ((uint16_t)0xC188u)

/*
 * MULU.W Dy,Dx / MULS.W Dy,Dx (Motorola MC68000 Family Programmer's
 * Reference Manual): R0302, scoped conservatively to the register-
 * direct source form only, the same "prove the mechanism on Dn,Dn
 * first" precedent R0298's own CHK Release already established.
 * Occupies AND's own top-nibble (`1100`) opmode `011` (MULU) and
 * `111` (MULS) - the exact territory this codebase's own AND.L/OR.L
 * doc comment (R0016) already named and excluded from AND's own
 * dispatch, and the same value (`0xC0C0`) `test_cpu_and.c`'s own
 * `OPCODE_AND_OPMODE_011_SHAPE` regression constant has independently
 * treated as MULU's own unclaimed territory since that Release.
 * `MULU.W Dy,Dx = 0xC0C0`, `MULS.W Dy,Dx = 0xC1C0` - confirmed by
 * direct substitution into AND's own already-verified `0xC080`
 * long-form base (opmode `010`), replacing it with `011`/`111`.
 *
 * Semantics: a genuine 16x16-bit-to-32-bit multiply - the FIRST
 * instruction in this codebase's own history where a result WIDER
 * than either operand is produced and stored. `MULU` treats both the
 * destination's own low word and the source's own low word as
 * UNSIGNED; `MULS` treats both as SIGNED (sign-extended to 32 bits
 * before multiplying). In EITHER case, the full 32-bit product is
 * mathematically guaranteed to fit in a signed OR unsigned 32-bit
 * result - a 16-bit-by-16-bit multiply can never overflow a 32-bit
 * product, which is exactly why `V`/`C` are unconditionally cleared
 * below rather than data-dependent: there is no boundary case to
 * hand-verify (unlike ADD/SUB/CMP), the same "fixed, not data-
 * dependent" CCR shape CLR/NOT/SWAP's own R0006 doc comment already
 * established, now applied to a two-operand instruction whose own
 * result WIDENS instead of narrowing or staying the same width.
 *
 * CCR: `N`/`Z` set from the full 32-bit result; `V`/`C`
 * unconditionally cleared; `X` not affected.
 *
 * **Scoped conservatively to `Dy,Dx` only this Release**: MULU's/
 * MULS's own real source is a general read-only twelve-form `<ea>`
 * (the same breadth CHK's own R0298/R0299 already proved out for a
 * DIFFERENT genuinely-new mechanism), deliberately deferred here so
 * the width-widening result mechanism gets its own dedicated
 * verification before combining it with eleven more addressing-mode
 * variations. `DIVU`/`DIVS` are deliberately NOT bundled with MULU/
 * MULS despite sharing the same opmode-011/111 territory in OR's own
 * top nibble: division introduces its own genuinely new mechanism
 * (divide-by-zero and quotient-overflow traps, vector 5) MULU/MULS
 * have no equivalent of, the same "split when a genuinely new
 * mechanism is introduced" reasoning R0290/R0291's own NEG/NEGX split
 * and R0292/R0293's own ADDX-then-ABCD split already established.
 * `DIVU.W Dy,Dx`'s own opcode (`0x80C0`) remains this codebase's own
 * active canary opcode, deliberately left untouched by this Release.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged - two
 * more table rows.
 */
#define AM_CPU_OPCODE_MULU_W_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULU_W_MATCH ((uint16_t)0xC0C0u)
#define AM_CPU_OPCODE_MULS_W_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULS_W_MATCH ((uint16_t)0xC1C0u)

/*
 * MULU.W/MULS.W's own remaining ten `<ea>` source addressing forms
 * (Motorola MC68000 Family Programmer's Reference Manual): R0303,
 * the natural follow-up R0302's own doc comment named explicitly -
 * the identical "prove the mechanism on Dn,Dn first, then extend to
 * every source form" precedent CHK's own R0298 -> R0299 pair already
 * established. With this Release, `MULU`/`MULS` reach the same
 * eleven-form addressing-mode completeness CHK already holds.
 *
 * Derivation: each submode's own MATCH is `AM_CPU_OPCODE_MULU_W_
 * DN_DN_MATCH` (`0xC0C0`) / `..._MULS_W..._MATCH` (`0xC1C0`) plus
 * `(mode << 3)` for AI/PI/PD/DI/IX (mode values 2/3/4/5/6
 * respectively), or the mode-111 base (`+0x38`) plus the register
 * sub-field (0/1/2/3/4) for AW/AL/PCDI/PCIX/IMM - the identical
 * derivation rule CHK's own R0299 doc comment established, re-applied
 * fresh here rather than assumed to transfer automatically. Verified
 * against real known-hardware values before implementation: `MULU.W
 * (A0),D0 = 0xC0D0` (mode 010) and `MULU.W #imm,D0 = 0xC0FC` (mode
 * 111, register 100) both match this derivation exactly, as does
 * `MULS.W #imm,D0 = 0xC1FC`. An-direct (mode `001`) is permanently
 * EXCLUDED from both mnemonics' own legal source set, the same
 * "address register contents are not a valid data operand" posture
 * CHK's own R0299 doc comment already established for its own bounds
 * value - no MASK/MATCH pair is defined for it here.
 *
 * No new collision-hazard analysis is required beyond what R0302's
 * own doc comment already established: opmode `011`/`111` has been
 * MULU's/MULS's own exclusive, permanently unclaimed territory within
 * AND's own top nibble since R0016, regardless of which mode/register
 * bits follow it in the opcode's own low six bits - re-confirmed
 * directly against EXG's own three real rows (`0xC140`/`0xC148`/
 * `0xC188`, R0300), whose own effective opmode-position bits (`101`/
 * `101`/`110`) are each distinct from both `011` and `111`.
 *
 * Semantics, CCR resolution (N/Z from the full 32-bit result, V/C
 * unconditionally cleared, X unaffected), and the width-widening
 * multiply itself are ALL identical to R0302's own `Dy,Dx` form -
 * only the SOURCE operand's own addressing-mode computation differs;
 * the destination register field (`Dx`, bits 11-9) and the multiply-
 * and-flags logic itself are factored into two new file-local shared
 * helpers, `mulu_w_finish`/`muls_w_finish`, reused by all eleven
 * source forms per mnemonic - the same "one proven mechanism, many
 * source forms" pattern CMPA's/MOVEA's own memory-form waves and
 * CHK's own `chk_check_bounds` (R0299) already established. The
 * refactor of `handle_mulu_w`/`handle_muls_w` to call these new
 * helpers was verified behavior-preserving by re-running R0302's own
 * frozen `test_cpu_mulu_muls` suite UNCHANGED before any new coverage
 * was added - the same "prove the refactor first, build on top of it
 * second" discipline R0299 established.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged - twenty
 * more table rows.
 */
#define AM_CPU_OPCODE_MULU_W_AI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULU_W_AI_MATCH  ((uint16_t)0xC0D0u)
#define AM_CPU_OPCODE_MULU_W_PI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULU_W_PI_MATCH  ((uint16_t)0xC0D8u)
#define AM_CPU_OPCODE_MULU_W_PD_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULU_W_PD_MATCH  ((uint16_t)0xC0E0u)
#define AM_CPU_OPCODE_MULU_W_DI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULU_W_DI_MATCH  ((uint16_t)0xC0E8u)
#define AM_CPU_OPCODE_MULU_W_IX_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULU_W_IX_MATCH  ((uint16_t)0xC0F0u)
#define AM_CPU_OPCODE_MULU_W_AW_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MULU_W_AW_MATCH  ((uint16_t)0xC0F8u)
#define AM_CPU_OPCODE_MULU_W_AL_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MULU_W_AL_MATCH  ((uint16_t)0xC0F9u)
#define AM_CPU_OPCODE_MULU_W_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MULU_W_PCDI_MATCH ((uint16_t)0xC0FAu)
#define AM_CPU_OPCODE_MULU_W_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MULU_W_PCIX_MATCH ((uint16_t)0xC0FBu)
#define AM_CPU_OPCODE_MULU_W_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MULU_W_IMM_MATCH  ((uint16_t)0xC0FCu)

#define AM_CPU_OPCODE_MULS_W_AI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULS_W_AI_MATCH  ((uint16_t)0xC1D0u)
#define AM_CPU_OPCODE_MULS_W_PI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULS_W_PI_MATCH  ((uint16_t)0xC1D8u)
#define AM_CPU_OPCODE_MULS_W_PD_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULS_W_PD_MATCH  ((uint16_t)0xC1E0u)
#define AM_CPU_OPCODE_MULS_W_DI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULS_W_DI_MATCH  ((uint16_t)0xC1E8u)
#define AM_CPU_OPCODE_MULS_W_IX_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MULS_W_IX_MATCH  ((uint16_t)0xC1F0u)
#define AM_CPU_OPCODE_MULS_W_AW_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MULS_W_AW_MATCH  ((uint16_t)0xC1F8u)
#define AM_CPU_OPCODE_MULS_W_AL_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MULS_W_AL_MATCH  ((uint16_t)0xC1F9u)
#define AM_CPU_OPCODE_MULS_W_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MULS_W_PCDI_MATCH ((uint16_t)0xC1FAu)
#define AM_CPU_OPCODE_MULS_W_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MULS_W_PCIX_MATCH ((uint16_t)0xC1FBu)
#define AM_CPU_OPCODE_MULS_W_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MULS_W_IMM_MATCH  ((uint16_t)0xC1FCu)

/*
 * DIVU.W Dy,Dx / DIVS.W Dy,Dx (Motorola MC68000 Family Programmer's
 * Reference Manual): R0304, scoped conservatively to the register-
 * direct source form only, the same "prove the mechanism on Dn,Dn
 * first" precedent R0298's own CHK Release and R0302's own MULU/MULS
 * Release already established. Occupies OR's own top-nibble (`1000`)
 * opmode `011` (DIVU) and `111` (DIVS) - the exact mirror-image
 * territory MULU's/MULS's own R0302 doc comment already named for
 * OR's top nibble, and the same value (`0x80C0`) this codebase's own
 * "legally-defined-but-undecoded" canary opcode has held continuously
 * since R0301's own STOP-to-DIVU migration. `DIVU.W Dy,Dx = 0x80C0`,
 * `DIVS.W Dy,Dx = 0x81C0` - confirmed by the identical opmode-bit-8
 * substitution MULU->MULS's own `0xC0C0`->`0xC1C0` shift already
 * established (opmode `111` vs `011` differs only in bit 8, adding
 * `0x0100`).
 *
 * Semantics: a genuine 32-bit-by-16-bit division producing a 16-bit
 * quotient (low word of `Dx`) and a 16-bit remainder (high word of
 * `Dx`) - the FIRST instruction in this codebase's own history that
 * can both TRAP on one specific operand value (divisor `0`, vector 5,
 * "Zero Divide") and independently ABORT WITHOUT TRAPPING on a
 * different specific condition (quotient overflow: the true
 * mathematical quotient does not fit in 16 bits). These are
 * genuinely different outcomes: division by zero is architecturally
 * undefined and MUST trap (matching CHK's/TRAPV's own "cannot
 * proceed" trap posture); quotient overflow is architecturally
 * DEFINED to simply abort the write and set `V`, no trap at all - the
 * FIRST instruction in this codebase's own history with two
 * independent non-trap-vs-trap failure paths for the same operation,
 * rather than one.
 *
 * `DIVU` treats both the dividend (`Dx`, full 32 bits) and the
 * divisor (`Dy`, low word) as UNSIGNED; `DIVS` treats both as SIGNED
 * (the divisor sign-extended to 32 bits before dividing). Truncating
 * division (toward zero) is used for `DIVS`, matching the C language's
 * own `/`/`%` operators since C99 - the remainder's own sign always
 * matches the dividend's own sign, requiring no manual adjustment.
 * `DIVS`'s own most-negative-dividend-by-`-1` case (`Dx == 0x80000000`,
 * `Dy == -1`) is detected and treated as a GUARANTEED overflow via a
 * bit-pattern comparison BEFORE any signed division is performed -
 * the same house style CLR's/NEG's own `0x80000000u`-masked boundary
 * checks already established - avoiding the C-level undefined
 * behavior `INT32_MIN / -1` would otherwise invoke.
 *
 * CCR: on a successful division, `N`/`Z` are set from the 16-bit
 * quotient's own sign/zero (bit 15, NOT the packed register's own bit
 * 31 - the remainder occupies the upper word, so `set_nz_flags` is
 * called on the quotient SIGN-EXTENDED to 32 bits, not on the raw
 * packed result), `V`/`C` unconditionally cleared. On quotient
 * overflow: `V` is set, `C` cleared, `Dx` is left COMPLETELY
 * UNCHANGED (a genuine value no-op, the identical shape CHK's own
 * in-bounds path already established) - `N`/`Z` are therefore left
 * completely UNTOUCHED too, the same R0298 "no data value exists to
 * reflect, so leave the field alone" resolution, deliberately NOT
 * R0293's own "compute something deterministic" resolution, since
 * unlike ABCD/SBCD/NBCD's own always-executing CCR update, DIVU/DIVS
 * genuinely has nothing to report on this path. On divide-by-zero:
 * the trap fires with NO prior CCR update at all (no data value of
 * any kind exists to derive N from, unlike CHK's own in-range-value
 * case) - the closest existing precedent is TRAPV's own "no CCR
 * write on either path" shape, not CHK's own "N written only when
 * trapping" shape. `X` is not affected on any path.
 *
 * **Scoped conservatively to `Dy,Dx` only this Release**: DIVU's/
 * DIVS's own real source is a general read-only twelve-form `<ea>`
 * (the same breadth MULU's/MULS's own R0302/R0303 pair already proved
 * out for a DIFFERENT genuinely-new mechanism), deliberately deferred
 * here so the trap-vs-abort mechanism gets its own dedicated
 * verification before combining it with eleven more addressing-mode
 * variations - the identical CHK-Dn,Dn-then-memory-forms and
 * MULU/MULS-Dy,Dx-then-memory-forms precedent, re-applied a third
 * time.
 *
 * **This Release performs the TENTH "own regression opcode now
 * real" correction** (R0018, R0280, R0294, R0295, R0296, R0297,
 * R0301, R0302, now R0304): implementing DIVU.W at `0x80C0` makes
 * `test_cpu_instruction_cycle.c`'s and `test_cpu_exception.c`'s own
 * `TEST_OPCODE_UNIMPLEMENTED` canary constant describe a real,
 * now-implemented instruction. Both files are corrected in this same
 * Release to use a fresh genuinely-unimplemented opcode. This
 * correction is explicitly the "less automatic" one R0301's own doc
 * comment anticipated: unlike every correction since R0280 (all flat,
 * zero-operand-field opcodes within the now-closed `0x4E70`-`0x4E77`
 * range), `0x80C0` is a real multi-field opcode. Rather than guess at
 * an unfamiliar mnemonic's own exact bit layout from memory (an
 * MOVEM/MOVEP candidate was considered and deliberately rejected
 * here: this codebase has no already-verified derivation for either
 * on record, and a wrong claim baked into a permanent doc comment is
 * worse than a boring but certain one), the new canary is chosen from
 * DIVU's own NEXT addressing-mode extension instead - `DIVU.W
 * (A0),D0` (`0x80D0`, mode `010`) - using the exact same `MASK/(mode
 * << 3)` derivation formula already proven correct twice (CHK's own
 * R0299, MULU's/MULS's own R0303), so its correctness is mechanical,
 * not recalled, and it stays narratively honest: DIVU's/DIVS's own
 * remaining ten `<ea>` source forms are this codebase's own genuine
 * next standing candidate for this exact family, the same follow-up
 * shape R0302 -> R0303 already established.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged and
 * `am_cpu_raise_exception` (ADR-0009) is reused verbatim for the
 * divide-by-zero trap - two more table rows.
 */
#define AM_CPU_OPCODE_DIVU_W_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVU_W_MATCH ((uint16_t)0x80C0u)
#define AM_CPU_OPCODE_DIVS_W_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVS_W_MATCH ((uint16_t)0x81C0u)

/*
 * DIVU.W/DIVS.W's own remaining ten `<ea>` source addressing forms
 * (Motorola MC68000 Family Programmer's Reference Manual): R0305,
 * the natural follow-up R0304's own doc comment named explicitly -
 * the identical "prove the mechanism on Dn,Dn first, then extend to
 * every source form" precedent CHK's own R0298 -> R0299 and MULU's/
 * MULS's own R0302 -> R0303 pairs already established. With this
 * Release, `DIVU`/`DIVS` reach the same eleven-form addressing-mode
 * completeness CHK and MULU/MULS already hold.
 *
 * Derivation: identical to MULU's/MULS's own R0303 formula, re-
 * applied to DIVU's/DIVS's own `Dy,Dx` base (`0x80C0`/`0x81C0`)
 * instead of MULU's/MULS's own (`0xC0C0`/`0xC1C0`) - each submode's
 * own MATCH is the base plus `(mode << 3)` for AI/PI/PD/DI/IX, or the
 * mode-111 base (`+0x38`) plus the register sub-field for AW/AL/
 * PCDI/PCIX/IMM. Verified against the same real-hardware cross-check
 * shape R0303 used: `DIVU.W (A0),D0 = 0x80D0` (mode 010) and `DIVU.W
 * #imm,D0 = 0x80FC` (mode 111, register 100) both match this
 * derivation exactly, as does `DIVS.W #imm,D0 = 0x81FC`. An-direct
 * (mode `001`) remains permanently EXCLUDED from both mnemonics' own
 * legal source set, matching CHK's own R0299 and MULU's/MULS's own
 * R0303 posture - no MASK/MATCH pair is defined for it here.
 *
 * Semantics, CCR resolution (the trap-vs-abort distinction, N/Z from
 * the 16-bit quotient's own bit 15/zero, V/C per outcome, X
 * unaffected), and the two-independent-failure-path mechanism itself
 * are ALL identical to R0304's own `Dy,Dx` form - only the SOURCE
 * operand's own addressing-mode computation differs; the destination
 * register field (`Dx`, bits 11-9) and the divide-and-flags logic
 * itself are supplied by R0304's own file-local shared helpers,
 * `divu_w_finish`/`divs_w_finish`, reused unchanged by all eleven
 * source forms per mnemonic - the same "one proven mechanism, many
 * source forms" pattern `chk_check_bounds` (R0299) and `mulu_w_
 * finish`/`muls_w_finish` (R0303) already established. No refactor
 * of `handle_divu_w`/`handle_divs_w` is needed this time (unlike
 * R0303's own refactor of `handle_mulu_w`/`handle_muls_w`): R0304
 * already wrote `handle_divu_w`/`handle_divs_w` to call the shared
 * helpers directly from their own first version, anticipating this
 * exact extension.
 *
 * **This Release performs the NINTH "own regression opcode now
 * real" correction** (R0018, R0280, R0294, R0295, R0296, R0297,
 * R0301, R0304, now R0305): implementing DIVU.W's own AI form at
 * `0x80D0` makes `test_cpu_instruction_cycle.c`'s and `test_cpu_
 * exception.c`'s own `TEST_OPCODE_UNIMPLEMENTED` canary constant
 * (chosen in R0304 from exactly this future candidate, named
 * explicitly at the time) describe a real, now-implemented
 * instruction. Both files are corrected in this same Release to use
 * a fresh genuinely-unimplemented opcode. Rather than guess at
 * another unfamiliar mnemonic's own bit layout (the same risk R0304's
 * own doc comment explicitly flagged), the new canary is DIVU's own
 * permanently-EXCLUDED An-direct slot (`0x80C8`, mode `001`) - a fact
 * already established by THIS SAME Release's own encoding derivation
 * above, not a fresh guess. Unlike every prior canary in this
 * codebase's own history (each chosen from a real mnemonic that WOULD
 * eventually become real, requiring its own future correction), this
 * slot is architecturally guaranteed to remain unclaimed permanently -
 * DIVU will never accept An-direct as a source, so this canary will
 * never need correcting again.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged - twenty
 * more table rows.
 */
#define AM_CPU_OPCODE_DIVU_W_AI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVU_W_AI_MATCH  ((uint16_t)0x80D0u)
#define AM_CPU_OPCODE_DIVU_W_PI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVU_W_PI_MATCH  ((uint16_t)0x80D8u)
#define AM_CPU_OPCODE_DIVU_W_PD_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVU_W_PD_MATCH  ((uint16_t)0x80E0u)
#define AM_CPU_OPCODE_DIVU_W_DI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVU_W_DI_MATCH  ((uint16_t)0x80E8u)
#define AM_CPU_OPCODE_DIVU_W_IX_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVU_W_IX_MATCH  ((uint16_t)0x80F0u)
#define AM_CPU_OPCODE_DIVU_W_AW_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_DIVU_W_AW_MATCH  ((uint16_t)0x80F8u)
#define AM_CPU_OPCODE_DIVU_W_AL_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_DIVU_W_AL_MATCH  ((uint16_t)0x80F9u)
#define AM_CPU_OPCODE_DIVU_W_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_DIVU_W_PCDI_MATCH ((uint16_t)0x80FAu)
#define AM_CPU_OPCODE_DIVU_W_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_DIVU_W_PCIX_MATCH ((uint16_t)0x80FBu)
#define AM_CPU_OPCODE_DIVU_W_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_DIVU_W_IMM_MATCH  ((uint16_t)0x80FCu)

#define AM_CPU_OPCODE_DIVS_W_AI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVS_W_AI_MATCH  ((uint16_t)0x81D0u)
#define AM_CPU_OPCODE_DIVS_W_PI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVS_W_PI_MATCH  ((uint16_t)0x81D8u)
#define AM_CPU_OPCODE_DIVS_W_PD_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVS_W_PD_MATCH  ((uint16_t)0x81E0u)
#define AM_CPU_OPCODE_DIVS_W_DI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVS_W_DI_MATCH  ((uint16_t)0x81E8u)
#define AM_CPU_OPCODE_DIVS_W_IX_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_DIVS_W_IX_MATCH  ((uint16_t)0x81F0u)
#define AM_CPU_OPCODE_DIVS_W_AW_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_DIVS_W_AW_MATCH  ((uint16_t)0x81F8u)
#define AM_CPU_OPCODE_DIVS_W_AL_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_DIVS_W_AL_MATCH  ((uint16_t)0x81F9u)
#define AM_CPU_OPCODE_DIVS_W_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_DIVS_W_PCDI_MATCH ((uint16_t)0x81FAu)
#define AM_CPU_OPCODE_DIVS_W_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_DIVS_W_PCIX_MATCH ((uint16_t)0x81FBu)
#define AM_CPU_OPCODE_DIVS_W_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_DIVS_W_IMM_MATCH  ((uint16_t)0x81FCu)

/*
 * MOVEM.W `<ea>`,register-list (Motorola MC68000 Family Programmer's
 * Reference Manual): R0306, scoped deliberately to the MEMORY-TO-
 * REGISTER (read) direction, WORD size only. This is the FIRST
 * genuinely new mechanism this codebase has faced since DIVU/DIVS's
 * own R0304 trap-vs-abort split: an instruction that transfers a
 * VARIABLE NUMBER of registers (0 to 16) selected by a 16-bit
 * register-list mask read as its own first extension word - no
 * addressing-mode instruction before this one has looped over
 * multiple register targets, or read more than one Memory value per
 * execution outside of a fixed two/three-operation shape.
 *
 * Cross-checked directly against Musashi's own opcode table and
 * `M68KMAKE_OP(movem, 16, er, ...)` handlers (the approved secondary
 * reference, Manifest's own Emu68/Musashi cross-check policy) BEFORE
 * writing any constant here - R0304's own doc comment explicitly
 * flagged the risk of guessing an unfamiliar mnemonic's own bit
 * layout from memory, and this Release deliberately avoided repeating
 * that mistake. Two entries were verified byte-for-byte against
 * Musashi's own explicit fixed-pattern table rows before trusting the
 * general derivation rule for the rest: `MOVEM.W <ea>,list (pcdi) =
 * 0x4CBA` and `(pcix) = 0x4CBB`, both confirmed exact matches.
 *
 * Encoding: fixed 10-bit prefix `0100110010` (top nibble `0100`,
 * matching every other `0100`-prefixed single/no-register-field
 * instruction in this codebase - CLR/NOT/JMP/JSR/PEA/LEA - since
 * MOVEM, like PEA and unlike CHK/MULU/DIVU, has NO separate
 * destination-register field of its own: bits 11-9 are part of the
 * FIXED prefix, not a wildcarded `Dx`) plus the standard 6-bit `<ea>`
 * field. `MASK`/`MATCH` therefore follow PEA's/JMP's own established
 * shape (`0xFFF8` for AI/PI/DI/IX, `0xFFFF` for AW/AL/PCDI/PCIX) -
 * NOT CHK's/MULU's/DIVU's own `0xF1F8`/`0xF1FF` shape, which
 * wildcards three EXTRA bits for a `Dx` field MOVEM does not have.
 * `mode << 3` substitution applied to the general base (`0x4C80`,
 * itself NOT a legal MOVEM opcode since mode `000` is Dn-direct,
 * outside MOVEM's own legal `<ea>` set - and already permanently
 * claimed by EXT.W, R0007) gives: AI=`0x4C90`, PI=`0x4C98`,
 * DI=`0x4CA8`, IX=`0x4CB0`, mode-111 base=`0x4CB8` (AW=`0x4CB8`,
 * AL=`0x4CB9`, PCDI=`0x4CBA`, PCIX=`0x4CBB`) - PD is deliberately
 * EXCLUDED from this Release's own encoding entirely: predecrement is
 * NOT a legal `<ea>` for the read direction on real hardware (you
 * never load registers FROM a decrementing pointer - confirmed
 * directly: Musashi's own opcode table has no `movem 16 er pd` row
 * at all, only `movem 16 re pd` for the WRITE direction), a genuinely
 * different exclusion reason than CHK's/MULU's/DIVU's own An-direct
 * exclusion.
 *
 * Semantics: `OPER_I_16()`-equivalent - the register-list mask is
 * read as the FIRST extension word (`pc+2`), BEFORE any `<ea>`-
 * specific extension word. This is the FIRST instruction in this
 * codebase's own history where the `<ea>`'s own extension word (for
 * DI/IX/AW/AL/PCDI/PCIX) sits at `pc+4` rather than `pc+2` - every
 * prior addressing-mode extension in this project placed its own
 * (single) extension word immediately after the opcode. For PCDI/
 * PCIX specifically, the PC-relative base is `pc+4` (the address OF
 * the displacement/brief extension word itself), NOT `pc+2` -
 * verified directly against Musashi's own `m68ki_get_ea_pcdi`, which
 * captures `REG_PC` only AFTER the register-list word has already
 * been read and PC internally advanced past it. This generalizes
 * (not contradicts) the "base = address of the actual extension word
 * being read" rule CHK's/MULU's/DIVU's own PCDI/PCIX forms already
 * established - those instructions only ever had ONE extension word,
 * so `pc+2` happened to satisfy both "immediately after the opcode"
 * and "the extension word's own address" simultaneously.
 *
 * Register-list bit order (read direction only - the WRITE
 * direction's own predecrement form uses a REVERSED order, deferred
 * to its own future Release): bit 0 = D0, bit 1 = D1, ..., bit 7 =
 * D7, bit 8 = A0, ..., bit 15 = A7 - verified directly against
 * Musashi's own `REG_DA[i]` indexing (`REG_DA[0..7]` = D0-D7,
 * `REG_DA[8..15]` = A0-A7). Each selected register receives its own
 * 16-bit Memory word SIGN-EXTENDED to the full 32-bit register width
 * (`MAKE_INT_16` in Musashi's own read-direction handlers) - matching
 * every prior word-sized read-into-a-32-bit-register precedent this
 * codebase already established (e.g. MOVE.W). The transfer loop reads
 * consecutive words starting at the computed `<ea>`, advancing by 2
 * per register transferred, in ASCENDING bit order (register 0 first
 * regardless of addressing mode) - re-confirmed directly for every
 * one of the eight forms rather than assumed to transfer uniformly.
 *
 * **A genuinely new atomicity question, resolved and disclosed
 * explicitly, not silently**: every prior instruction in this
 * codebase either performs ONE fallible Memory operation, or a FIXED
 * small number (two or three) at KNOWN points, and on ANY failure
 * leaves `cpu` completely unchanged - the established, uniform
 * discipline since R0025. MOVEM.W can perform UP TO SIXTEEN separate
 * fallible reads in one execution, and on real MC68000 hardware, a
 * failure partway through does NOT roll back registers already
 * loaded before the fault - the instruction is genuinely NOT atomic
 * at the per-register level. This Release makes the SAME choice,
 * disclosed explicitly rather than silently deviating from the
 * established idiom: if a Memory read fails on register N (N > 0),
 * registers 0..N-1 remain loaded with their own already-transferred
 * values, and the function returns the failing status immediately.
 * `pc` and the source addressing register (postincrement's own `An`)
 * are the ONE exception kept fully atomic even here: `pc` is only
 * ever advanced on FULL success (mirroring every prior handler's own
 * "commit last" discipline), and PI's own `An` postincrement is only
 * committed after every selected register has been successfully
 * transferred - matching Musashi's own `AY = ea;` placement AFTER its
 * own transfer loop, not per-iteration.
 *
 * MOVEM never touches the CCR (no N/Z/V/C/X effect of any kind),
 * matching PEA's/LEA's own already-established "pure data movement,
 * zero flag effect" posture.
 *
 * **Scoped deliberately to WORD size, READ direction only this
 * Release**: `MOVEM.L` (extends the identical mechanism to 32-bit
 * transfers, no new mechanism of its own beyond width - confirmed by
 * direct inspection of Musashi's own `movem, 32, er, ...` handlers,
 * which are byte-for-byte structurally identical to the word-size
 * ones shown above) and the WRITE direction (register-to-memory,
 * which introduces predecrement's own REVERSED register-list bit
 * order as a genuinely distinct sub-mechanism - `REG_DA[15-i]` in
 * Musashi's own `movem, .., re, pd` handlers, confirmed directly, NOT
 * assumed to mirror the read direction) are BOTH deliberately
 * deferred to their own future Releases, the same "prove the new
 * mechanism on its simplest slice first" discipline CHK's/MULU's/
 * DIVU's own Dn,Dn-first precedent already established, applied here
 * to size and direction instead of addressing-mode breadth. `MOVEP`
 * is an entirely unrelated mnemonic (byte-interleaved I/O-port
 * transfer, no register-list mechanism at all) despite superficial
 * naming similarity, and is NOT bundled here.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) and CPU-Memory
 * interaction (ADR-0005) are unchanged in SHAPE - `am_memory_read16`
 * is called in a loop instead of a fixed number of times, a data-flow
 * detail, not an architectural boundary change.
 */
#define AM_CPU_OPCODE_MOVEM_W_ER_AI_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_W_ER_AI_MATCH  ((uint16_t)0x4C90u)
#define AM_CPU_OPCODE_MOVEM_W_ER_PI_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_W_ER_PI_MATCH  ((uint16_t)0x4C98u)
#define AM_CPU_OPCODE_MOVEM_W_ER_DI_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_W_ER_DI_MATCH  ((uint16_t)0x4CA8u)
#define AM_CPU_OPCODE_MOVEM_W_ER_IX_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_W_ER_IX_MATCH  ((uint16_t)0x4CB0u)
#define AM_CPU_OPCODE_MOVEM_W_ER_AW_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_W_ER_AW_MATCH  ((uint16_t)0x4CB8u)
#define AM_CPU_OPCODE_MOVEM_W_ER_AL_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_W_ER_AL_MATCH  ((uint16_t)0x4CB9u)
#define AM_CPU_OPCODE_MOVEM_W_ER_PCDI_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_W_ER_PCDI_MATCH ((uint16_t)0x4CBAu)
#define AM_CPU_OPCODE_MOVEM_W_ER_PCIX_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_W_ER_PCIX_MATCH ((uint16_t)0x4CBBu)

/*
 * MOVEM.W register-list,`<ea>` (Motorola MC68000 Family Programmer's
 * Reference Manual): R0307, the write (register-to-memory) direction
 * counterpart to R0306's own read direction, word size only. Cross-
 * checked directly against Musashi's own `M68KMAKE_OP(movem, 16, re,
 * ...)` handlers BEFORE any constant was written, the same discipline
 * R0306 established.
 *
 * Encoding: fixed 10-bit prefix `0100100010` (direction bit at
 * position 10 clear, `0`, vs the read direction's own `1` - the ONE
 * bit distinguishing the two directions' own otherwise-identical
 * prefix shape) plus the standard 6-bit `<ea>` field. General base
 * (mode `000`): `0x4880` - this is NOT merely structurally excluded
 * the way the read direction's own mode-000 base was (which lived at
 * a DIFFERENT value, `0x4C80`, never actually colliding with
 * anything): the WRITE direction's own general base is the EXACT SAME
 * bit pattern as EXT.W's own real opcode (`0x4880`-`0x4887`, R0007) -
 * confirmed by direct computation, not assumed from the read
 * direction's own analogous-but-distinct finding. `mode << 3`
 * substitution gives: AI=`0x4890`, PD=`0x48A0` (verified byte-for-
 * byte against Musashi's own explicit `movem 16 re pd` row,
 * `0100100010100...` = `0x48A0`, an exact match), DI=`0x48A8`,
 * IX=`0x48B0`, mode-111 base=`0x48B8` (AW=`0x48B8`, AL=`0x48B9`).
 *
 * PI, PCDI, PCIX, and IMM are ALL excluded from the write direction -
 * confirmed directly via Musashi's own opcode table, which has no
 * `movem 16 re pi/pcdi/pcix` row of any kind: postincrement is not a
 * legal MOVEM write destination (mirroring the read direction's own
 * PD exclusion, for the same "wrong direction of travel" reason),
 * and PC-relative/immediate are never legal write destinations for
 * ANY instruction in this codebase (matching MOVE's own R0053/R0055
 * finding).
 *
 * Semantics: register-list mask at `pc+2` (identical ordering to the
 * read direction), each selected register's own LOW WORD written to
 * consecutive addresses (TRUNCATED to 16 bits, the mirror of the read
 * direction's own sign-extension - matching every prior write-
 * direction word-size precedent in this codebase). Register-list bit
 * order for AI/DI/IX/AW/AL is IDENTICAL to the read direction (bit 0
 * = D0, ..., bit 15 = A7) - re-confirmed directly via Musashi's own
 * `movem 16 re .` handler (`REG_DA[i]`, ascending, no reversal).
 *
 * **PD's own REVERSED register-list bit order - the genuinely
 * distinct sub-mechanism this Release exists to prove**: confirmed
 * directly via Musashi's own `movem 16 re pd` handler, `REG_DA[15-i]`
 * - bit 0 = A7, bit 1 = A6, ..., bit 7 = A0, bit 8 = D7, ..., bit 15 =
 * D0, the EXACT OPPOSITE of every other MOVEM form in this codebase.
 * PD also decrements the address BEFORE each write (not after, unlike
 * every other write-direction addressing mode this codebase has ever
 * implemented), mirroring the mirror-image relationship postincrement
 * and predecrement already have for every earlier instruction.
 * **If the addressing register itself is included in PD's own
 * register list, the value written is its own ORIGINAL (pre-
 * instruction) value, not a partially-decremented one** - verified
 * directly against Musashi's own code structure (`AY` is read into a
 * local variable ONCE before the loop; the real register file entry
 * is untouched until `AY = ea;` runs AFTER the entire loop completes,
 * so `REG_DA[15-i]` for that specific bit always reads the original,
 * pre-instruction value) - this codebase's own implementation
 * achieves the identical result naturally, simply by reading the
 * register file directly each iteration and deferring the address-
 * register commit to the very end, with no special-case code needed.
 *
 * CCR and the disclosed non-atomic mid-instruction failure policy are
 * BOTH identical to R0306's own read direction (see AM_CPU_OPCODE_
 * MOVEM_W_ER_AI_MASK's own doc comment for the full rationale) - no
 * flag effect of any kind, and a Memory write failure partway through
 * does not roll back writes already committed, matching real MC68000
 * hardware's own non-atomic behavior. The addressing register's own
 * update (predecrement's `An`) is, as with the read direction's own
 * postincrement, committed only after the ENTIRE transfer succeeds.
 *
 * **Scoped deliberately to WORD size this Release**: `MOVEM.L`
 * (register-to-memory) extends the identical mechanism to 32-bit
 * transfers with no new mechanism of its own (confirmed by direct
 * inspection of Musashi's own `movem, 32, re, ...` handlers), and
 * remains deliberately deferred, matching R0306's own scoping. With
 * this Release, MOVEM.W reaches its own COMPLETE addressing surface
 * (both directions, all legal forms) at word size - only `.L` size
 * remains before MOVEM's own entire scope is closed.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged - six
 * more table rows.
 */
#define AM_CPU_OPCODE_MOVEM_W_RE_AI_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_W_RE_AI_MATCH  ((uint16_t)0x4890u)
#define AM_CPU_OPCODE_MOVEM_W_RE_PD_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_W_RE_PD_MATCH  ((uint16_t)0x48A0u)
#define AM_CPU_OPCODE_MOVEM_W_RE_DI_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_W_RE_DI_MATCH  ((uint16_t)0x48A8u)
#define AM_CPU_OPCODE_MOVEM_W_RE_IX_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_W_RE_IX_MATCH  ((uint16_t)0x48B0u)
#define AM_CPU_OPCODE_MOVEM_W_RE_AW_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_W_RE_AW_MATCH  ((uint16_t)0x48B8u)
#define AM_CPU_OPCODE_MOVEM_W_RE_AL_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_W_RE_AL_MATCH  ((uint16_t)0x48B9u)

/*
 * MOVEM.L `<ea>`,register-list AND MOVEM.L register-list,`<ea>`
 * (Motorola MC68000 Family Programmer's Reference Manual): R0308,
 * extending R0306's/R0307's own already-proven mechanism (both
 * directions, word size) to 32-bit transfers. Batched as ONE Release
 * covering all fourteen forms (unlike R0306/R0307's own two-Release
 * split): confirmed via direct inspection of Musashi's own `movem,
 * 32, ...` handlers that NO genuinely new mechanism is introduced -
 * only the size bit and the per-register transfer width change,
 * matching the CPU Release Optimization Protocol's own "batch
 * aggressively once a mechanism is proven" guidance, in contrast to
 * R0306/R0307's own deliberate split (which existed specifically to
 * isolate predecrement's own then-unproven reversed-bit-order
 * sub-mechanism).
 *
 * Encoding: identical `mode << 3` derivation, with the SIZE bit (bit
 * 6) set (`+0x40` relative to each word-size MATCH already frozen by
 * R0306/R0307) - re-verified against Musashi's own compact table for
 * two representative rows before trusting the general `+0x40`
 * substitution: `movem 32 re .` (general write base) = `0x48C0`
 * (word-size base `0x4880` + `0x40`), and `movem 32 er .` (general
 * read base) = `0x4CC0` (word-size base `0x4C80` + `0x40`) - both
 * exact matches. `MOVEM.L register-list,-(An)`'s own PD form lands at
 * `0x48E0` (`0x48A0` + `0x40`) - at register 7 (`0x48E7`), this is
 * the well-known real-world `MOVEM.L D0-D7/A0-A6,-(SP)` constant
 * ("save all registers"), now independently corroborated through TWO
 * separate derivation paths (this formula AND direct Musashi table
 * lookup) rather than recalled from memory alone.
 *
 * Semantics: identical to R0306's/R0307's own word-size mechanism in
 * every respect (register-list bit order, ascending vs. predecrement's
 * own reversal, the two-extension-word ordering, the disclosed non-
 * atomic failure policy, zero CCR effect) EXCEPT the per-register
 * transfer width (32 bits, `am_memory_read32`/`am_memory_write32`,
 * `+4` per register instead of `+2`) and ONE genuinely distinct
 * quirk, confirmed directly against Musashi's own `movem, 32, re, pd`
 * handler and preserved exactly: **predecrement's own long-size write
 * is NOT a single 32-bit write** - it performs TWO SEPARATE 16-bit
 * writes, the LOW word at `ea+2` FIRST, then the HIGH word at `ea`
 * SECOND (the opposite of address order) - not the generic
 * `am_memory_write32` idiom every other write-direction handler in
 * this codebase uses. This ordering is preserved deliberately (not
 * simplified to a single 32-bit write) because it changes the
 * OBSERVABLE partial-failure state under this Release's own
 * established non-atomic disclosure policy: if the SECOND write (the
 * high word, at the lower address) fails, the LOW word at `ea+2` was
 * ALREADY committed. Every other addressing form (read direction in
 * full; write direction's own AI/DI/IX/AW/AL) uses a single plain
 * `am_memory_read32`/`am_memory_write32` call per register, matching
 * every prior `.L`-sized Memory access precedent in this codebase.
 *
 * With this Release, MOVEM reaches its own COMPLETE scope: both
 * sizes, both directions, every legal addressing form.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged -
 * fourteen more table rows.
 */
#define AM_CPU_OPCODE_MOVEM_L_ER_AI_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_L_ER_AI_MATCH  ((uint16_t)0x4CD0u)
#define AM_CPU_OPCODE_MOVEM_L_ER_PI_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_L_ER_PI_MATCH  ((uint16_t)0x4CD8u)
#define AM_CPU_OPCODE_MOVEM_L_ER_DI_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_L_ER_DI_MATCH  ((uint16_t)0x4CE8u)
#define AM_CPU_OPCODE_MOVEM_L_ER_IX_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_L_ER_IX_MATCH  ((uint16_t)0x4CF0u)
#define AM_CPU_OPCODE_MOVEM_L_ER_AW_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_L_ER_AW_MATCH  ((uint16_t)0x4CF8u)
#define AM_CPU_OPCODE_MOVEM_L_ER_AL_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_L_ER_AL_MATCH  ((uint16_t)0x4CF9u)
#define AM_CPU_OPCODE_MOVEM_L_ER_PCDI_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_L_ER_PCDI_MATCH ((uint16_t)0x4CFAu)
#define AM_CPU_OPCODE_MOVEM_L_ER_PCIX_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_L_ER_PCIX_MATCH ((uint16_t)0x4CFBu)

#define AM_CPU_OPCODE_MOVEM_L_RE_AI_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_L_RE_AI_MATCH  ((uint16_t)0x48D0u)
#define AM_CPU_OPCODE_MOVEM_L_RE_PD_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_L_RE_PD_MATCH  ((uint16_t)0x48E0u)
#define AM_CPU_OPCODE_MOVEM_L_RE_DI_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_L_RE_DI_MATCH  ((uint16_t)0x48E8u)
#define AM_CPU_OPCODE_MOVEM_L_RE_IX_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVEM_L_RE_IX_MATCH  ((uint16_t)0x48F0u)
#define AM_CPU_OPCODE_MOVEM_L_RE_AW_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_L_RE_AW_MATCH  ((uint16_t)0x48F8u)
#define AM_CPU_OPCODE_MOVEM_L_RE_AL_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVEM_L_RE_AL_MATCH  ((uint16_t)0x48F9u)

/*
 * MOVEP.W/.L Dx,(d16,Ay) AND MOVEP.W/.L (d16,Ay),Dx (Motorola MC68000
 * Family Programmer's Reference Manual): R0309, an entirely unrelated
 * mnemonic from MOVEM despite the superficial naming similarity - a
 * BYTE-INTERLEAVED transfer between a data register and Memory,
 * historically used to talk to 8-bit-wide peripheral chips over a
 * 16-bit address bus (matching the real Amiga's own CIA chip access
 * pattern, though Aminds' own Custom Chips emulation remains out of
 * scope per the Manifest). Cross-checked directly against Musashi's
 * own compact opcode table and `M68KMAKE_OP(movep, ...)` handlers
 * BEFORE any constant was written, the same discipline R0304's/
 * R0306's own explicit lessons established.
 *
 * Encoding: fixed top nibble `0000`, `Dx` in bits 11-9 (wildcarded),
 * a fixed `1` marker at bit 8, a 2-bit opmode field at bits 7-6
 * encoding BOTH direction and size together (`00`=read/word,
 * `01`=read/long, `10`=write/word, `11`=write/long), a fixed `001` at
 * bits 5-3, and `Ay` in bits 2-0 (wildcarded) - MASK `0xF1F8` for all
 * four forms (the same Dy,Dx-shaped wildcard pattern CHK's/MULU's/
 * DIVU's own register-direct forms already established, here
 * wildcarding `Dx`/`Ay` instead of `Dx`/`Dy`). Derived programmatically
 * bit-by-bit from Musashi's own compact table strings and re-verified
 * by direct inspection before trusting the result: `MOVEP.W (er) =
 * 0x0108`, `MOVEP.L (er) = 0x0148`, `MOVEP.W (re) = 0x0188`,
 * `MOVEP.L (re) = 0x01C8`.
 *
 * Addressing: MOVEP ALWAYS uses exactly ONE addressing mode -
 * `(d16,Ay)`, the SAME Address Register Indirect with Displacement
 * mechanism this codebase has already proven many times over (R0037
 * and every DI-form handler since) - no new addressing-mode
 * mechanism is introduced. `pc` always advances by `+4` (opcode word
 * + one 16-bit displacement extension word), for BOTH sizes - unlike
 * MOVEM, there is no register-list mask, so no second extension word
 * exists at any point.
 *
 * Semantics - THE genuinely new mechanism this Release introduces: a
 * BYTE-INTERLEAVED transfer, not a contiguous one. Each byte of the
 * register occupies its own 16-bit-spaced Memory location: for `.W`,
 * the register's own HIGH byte transfers at `ea`, the LOW byte at
 * `ea+2` (TWO bytes total, spanning a 4-byte address range). For
 * `.L`, all four bytes transfer MOST-significant-first, at `ea`,
 * `ea+2`, `ea+4`, `ea+6` (spanning an 8-byte address range) - verified
 * directly against Musashi's own `movep, .., re/er, .` handlers,
 * confirmed byte-for-byte rather than assumed from the word-size
 * shape. The read direction's own `.W` form PRESERVES the destination
 * register's own upper word (`MASK_OUT_BELOW_16` in Musashi's own
 * code) - a genuine partial-register write, matching MOVE.W's own
 * R0009 "only the affected width changes" idiom; the `.L` form
 * replaces the entire register, since all 32 bits are supplied.
 *
 * This is the FIRST CPU handler in this codebase's own history to
 * call `am_memory_write8` directly - every prior byte-sized write
 * handler wrote a byte as part of a wider partial-width register
 * update (`cpu->d[reg] = (cpu->d[reg] & mask) | byte`), never a
 * standalone byte-granular Memory write. `am_memory_write8`'s own
 * doc comment in am_memory.h (which stated "not called by any CPU
 * handler" since R0027) is corrected by this Release to name MOVEP
 * as its first real caller.
 *
 * CCR: MOVEP never touches any CCR bit (no flag-related code appears
 * anywhere in Musashi's own handlers), matching MOVE's/MOVEM's own
 * "pure data transfer" posture.
 *
 * The disclosed non-atomic mid-instruction failure policy (R0306's
 * own established choice for MOVEM) applies identically here: a
 * Memory access failure on a later byte does not roll back bytes
 * already transferred earlier in the same instruction.
 *
 * With this Release, every named mnemonic this codebase's own
 * milestone tracking has carried as "not yet started" since early in
 * the CPU Architecture milestone is now at least minimally addressed.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged - four
 * more table rows.
 */
#define AM_CPU_OPCODE_MOVEP_W_ER_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEP_W_ER_MATCH ((uint16_t)0x0108u)
#define AM_CPU_OPCODE_MOVEP_L_ER_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEP_L_ER_MATCH ((uint16_t)0x0148u)
#define AM_CPU_OPCODE_MOVEP_W_RE_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEP_W_RE_MATCH ((uint16_t)0x0188u)
#define AM_CPU_OPCODE_MOVEP_L_RE_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEP_L_RE_MATCH ((uint16_t)0x01C8u)

#define AM_CPU_OPCODE_SBCD_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SBCD_MATCH   ((uint16_t)0x8100u)
#define AM_CPU_OPCODE_SBCD_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SBCD_PD_MATCH ((uint16_t)0x8108u)

/*
 * NBCD Dn AND all seven data-alterable `<ea>` memory forms (Motorola
 * MC68000 Family Programmer's Reference Manual): R0294, the deferred
 * single-operand sibling of R0293's own ABCD/SBCD - the last member
 * of the entire "extend" family (ADDX/SUBX/ABCD/SBCD/NEGX/NBCD) to be
 * implemented. Occupies opmode `00` in the `0100 1000 oo mmmrrr` row
 * SWAP (`01`, R0006) and EXT.W/EXT.L (`10`/`11`, R0007) already share
 * - confirmed genuinely unclaimed by direct inspection of
 * `AM_CPU_OPCODE_EXT_W_MASK`'s own doc comment above, which already
 * documents SWAP=`01`/EXT.W=`10`/EXT.L=`11` and leaves `00`
 * unassigned. Unlike SWAP/EXT (register-direct only), NBCD extends
 * across the full seven-form data-alterable memory ladder, the same
 * `+0x10`-per-mode shape CLR/NEG/NOT/NEGX already established -
 * confirmed collision-free by a proactive grep across the entire
 * header for `0x4810`-`0x483F` before any code was written.
 *
 * NBCD is ALWAYS byte-sized (packed BCD), like ABCD/SBCD - no size
 * field exists, and unlike CLR/NEG/NOT/NEGX's own three-size ladder,
 * NBCD occupies only ONE opcode per addressing mode.
 *
 * **This Release required correcting NBCD's own opcode (`0x4800`) out
 * of two pre-existing test files**, where it had served as the
 * "legally-defined-but-undecoded" canary opcode since R0280 (moved
 * there when R0280 made TRAP #0 real) - `test_cpu_instruction_cycle.c`
 * and `test_cpu_exception.c`, both explicitly flagged in
 * `CPU_MILESTONE_STATE.md` since R0280 anticipating exactly this
 * correction. Replaced with `TAS.B Dn` (`0x4AC0`), confirmed via
 * direct inspection of `AM_CPU_OPCODE_TST_*`'s own doc comment
 * (which already documents TAS's own untouched `0x4AC0`-`0x4AFF`
 * range) and a proactive grep to still be genuinely unimplemented -
 * the third correction of this "own regression opcode now real"
 * class this codebase has applied (R0018, R0280, R0287).
 *
 * Semantics: `result = 0 -BCD operand -BCD X`, the SAME two-nibble
 * decimal-correction algorithm R0293's own SBCD established, applied
 * with the minuend fixed at 0 - the identical "subtraction from a
 * fixed zero minuend" relationship NEGX (R0291) has to SUBX, now
 * completing the same pattern for the BCD side of the extend family.
 * CCR: identical resolution to ABCD/SBCD (Z sticky via `set_negx_nz_
 * flags`; `N` from the result's own sign bit and `V` unconditionally
 * cleared, this codebase's own documented resolution of the Motorola
 * manual's "Undefined" status for both fields, established by R0293).
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged - eight
 * more table rows. Applying R0293's own already-proven BCD algorithm
 * with a fixed zero minuend, combined with R0264's own clean-write
 * memory-form template, is a data-flow detail, not a new mechanism.
 */
#define AM_CPU_OPCODE_NBCD_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NBCD_MATCH   ((uint16_t)0x4800u)
#define AM_CPU_OPCODE_NBCD_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NBCD_AI_MATCH ((uint16_t)0x4810u)
#define AM_CPU_OPCODE_NBCD_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NBCD_PI_MATCH ((uint16_t)0x4818u)
#define AM_CPU_OPCODE_NBCD_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NBCD_PD_MATCH ((uint16_t)0x4820u)
#define AM_CPU_OPCODE_NBCD_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NBCD_DI_MATCH ((uint16_t)0x4828u)
#define AM_CPU_OPCODE_NBCD_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_NBCD_IX_MATCH ((uint16_t)0x4830u)
#define AM_CPU_OPCODE_NBCD_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NBCD_AW_MATCH ((uint16_t)0x4838u)
#define AM_CPU_OPCODE_NBCD_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_NBCD_AL_MATCH ((uint16_t)0x4839u)

/*
 * TAS.B Dn AND all seven data-alterable `<ea>` memory forms (Motorola
 * MC68000 Family Programmer's Reference Manual): R0295. Reuses TST's
 * own top byte (`0x4A`) and mode ladder, repurposing the otherwise-
 * illegal size-field value `11` (TST itself only ever uses `00`/`01`/
 * `10`) - confirmed genuinely unclaimed by direct inspection of
 * `AM_CPU_OPCODE_TST_B_MASK`'s own already-frozen constants (base
 * `0x4A00`; TAS's own base is `0x4A00 | 0xC0 = 0x4AC0`), the exact
 * relationship this codebase's own `test_cpu_instruction_cycle.c`/
 * `test_cpu_exception.c` doc comments have already documented since
 * R0294 (`0x4AC0`-`0x4AFF` was TAS's own reserved range, used as their
 * own canary opcode until this Release makes it real). Same `+0x10`-
 * per-addressing-mode ladder as every other single-operand family in
 * this codebase, restricted to the SAME seven data-alterable forms
 * CLR/NOT/NEG/NEGX/NBCD already use (no PC-relative or immediate
 * forms - TAS's own destination must be legally writable). The
 * highest slot this ladder reaches, `(xxx).L` at `0x4AF9`, sits safely
 * below the already-frozen `ILLEGAL` opcode (`0x4AFC`, R0279) with
 * `0x4AFA`-`0x4AFB` genuinely unused by either - confirmed by a
 * proactive grep before any code was written.
 *
 * **This Release performs the FOURTH "own regression opcode now
 * real" correction this codebase has needed** (R0018, R0280, R0294,
 * now R0295): TAS's own opcode (`0x4AC0`) has served as the
 * "legally-defined-but-undecoded" canary value in
 * `test_cpu_instruction_cycle.c`/`test_cpu_exception.c` since R0294's
 * own NBCD correction. Replaced with `RTR` (`0x4E77`) - a single
 * fixed-value instruction with no size/register/addressing-mode
 * fields at all, deliberately chosen as a MORE STABLE canary than
 * TAS's own multi-form opcode was: RTR can never be "partially"
 * implemented one addressing mode at a time the way TAS/NBCD/CLR/etc.
 * can, so a future canary-opcode correction can only ever be triggered
 * by RTR's own single, all-or-nothing implementation - confirmed
 * genuinely unimplemented (no `AM_CPU_OPCODE_RTR_*` constant exists
 * anywhere) by a proactive grep before this choice was made.
 *
 * Semantics: TAS tests the operand's own CURRENT (pre-modification)
 * value - setting N/Z from it exactly like TST already does (the
 * SAME non-sticky `set_nz_flags` helper, not NEGX's own sticky-Z
 * variant: TAS has no "extend" relationship to any other instruction)
 * - then unconditionally sets bit 7 of that same operand and writes
 * it back. `V`/`C` are unconditionally cleared; `X` is left
 * completely UNAFFECTED - the same "X unaffected" CCR shape CLR's/
 * NOT's own R0006/R0104 doc comment already established, not a new
 * mechanism.
 *
 * Known simplification (see `specs/tas_semantics.md`): real MC68000
 * hardware performs TAS's own read-modify-write as an INDIVISIBLE
 * locked bus cycle specifically so TAS remains safe as a
 * multiprocessor test-and-set primitive. This codebase does not model
 * bus arbitration or multiprocessor contention at all (Manifest Sec
 * 20.1/20.3, blocked until a much later milestone), so this
 * indivisibility guarantee is not represented - functionally
 * identical for single-CPU emulation, the same posture every prior
 * Release's own "no bus-cycle timing modeled" disclosure already
 * takes.
 *
 * NO NEW ADR: the dispatch mechanism (ADR-0007) is unchanged - eight
 * more table rows. Reusing TST's own non-sticky N/Z formula combined
 * with R0264's own clean-write memory-form template is a data-flow
 * detail, not a new mechanism.
 */
#define AM_CPU_OPCODE_TAS_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TAS_MATCH   ((uint16_t)0x4AC0u)
#define AM_CPU_OPCODE_TAS_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TAS_AI_MATCH ((uint16_t)0x4AD0u)
#define AM_CPU_OPCODE_TAS_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TAS_PI_MATCH ((uint16_t)0x4AD8u)
#define AM_CPU_OPCODE_TAS_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TAS_PD_MATCH ((uint16_t)0x4AE0u)
#define AM_CPU_OPCODE_TAS_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TAS_DI_MATCH ((uint16_t)0x4AE8u)
#define AM_CPU_OPCODE_TAS_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TAS_IX_MATCH ((uint16_t)0x4AF0u)
#define AM_CPU_OPCODE_TAS_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_TAS_AW_MATCH ((uint16_t)0x4AF8u)
#define AM_CPU_OPCODE_TAS_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_TAS_AL_MATCH ((uint16_t)0x4AF9u)

/*
 * EXT.W Dn, EXT.L Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): encoding 0100 1000 opmode 000 rrr, where opmode (bits 7-6)
 * selects the sign-extension width and rrr (bits 2-0) selects the
 * register - same tightest-possible-wildcard mask shape as
 * CLR.L/NOT.L/SWAP. SWAP's own opcode (0x4840) shares this top byte
 * (0x48), discriminated by these same 2 opmode bits: SWAP=01,
 * EXT.W=10, EXT.L=11 - see test_cpu_swap.c's and test_cpu_ext.c's
 * misdecode regressions.
 *
 *   EXT.W Dn:  0100 1000 10 000 rrr  (byte -> word sign extension)
 *   EXT.L Dn:  0100 1000 11 000 rrr  (word -> long sign extension)
 *
 * No EXTB.L (byte -> long, opmode 111): MC68020+ only, architecturally
 * absent from the MC68000 this project targets - not a deferral. See
 * releases/R0007_CPU_Sign_Extension/specs/ext_semantics.md.
 */
#define AM_CPU_OPCODE_EXT_W_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EXT_W_MATCH ((uint16_t)0x4880u)
#define AM_CPU_OPCODE_EXT_L_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EXT_L_MATCH ((uint16_t)0x48C0u)

/*
 * MOVE.L Dn,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): encoding 00 10 DDD 000 000 SSS (destination register in
 * bits 11-9, destination mode fixed at 000 = Dn direct, source mode
 * fixed at 000 = Dn direct, source register in bits 2-0). MOVE's size
 * field (bits 13-12) is idiosyncratic: 01=byte, 11=word, 10=long -
 * NOT the same encoding CLR.L/NOT.L used for their own size fields.
 *
 * Destination-mode adjacency: when the destination-mode field is 001
 * (address register direct) instead of 000, the real MC68000 treats
 * the opcode as MOVEA, not MOVE - MOVEA affects NO condition codes,
 * the opposite of MOVE's N/Z/V/C behavior. This mask fixes the
 * destination-mode bits at exactly 000, so a MOVEA-shaped opcode
 * (e.g. 0x2040) correctly does not match here. See
 * releases/R0008_CPU_Register_To_Register_Move/specs/move_semantics.md
 * and the dedicated regression test in tests/machine/test_cpu_move.c.
 */
#define AM_CPU_OPCODE_MOVE_L_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_L_DN_DN_MATCH ((uint16_t)0x2000u)

/*
 * MOVE.B Dn,Dn, MOVE.W Dn,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): same general MOVE encoding as MOVE.L above -
 * only the size field (bits 13-12) differs: 01=byte, 11=word
 * (10=long, already used by MOVE_L). Both fix destination/source mode
 * at 000 (Dn direct both sides), identical mask shape to MOVE.L's.
 *
 *   MOVE.B Dn,Dn: 00 01 DDD 000 000 SSS
 *   MOVE.W Dn,Dn: 00 11 DDD 000 000 SSS
 *
 * Verified: MOVE.B D0,D1 = 0x1200 (0x1200 & 0xF1F8 == 0x1000).
 * MOVE.W D0,D1 = 0x3200 (0x3200 & 0xF1F8 == 0x3000).
 *
 * Destination-mode-001 adjacency is a DIFFERENT real-hardware fact per
 * size (Manifest Sec 4.2/20.2 - do not conflate):
 *   - .W: destination mode 001 is legitimate MOVEA.W (different
 *     mnemonic, no CCR effect) - same fact as MOVE.L's MOVEA.L
 *     adjacency above.
 *   - .B: destination mode 001 is a RESERVED/ILLEGAL opcode pattern -
 *     no MOVEA.B exists on real MC68000 hardware (address registers
 *     cannot hold byte quantities); real silicon traps as Illegal
 *     Instruction. This project doesn't yet generate that exception
 *     (deferred, unchanged posture) - both cases surface identically
 *     as AM_ERROR_OPCODE_NOT_IMPLEMENTED here, but the underlying
 *     fact differs and is documented precisely in
 *     releases/R0009_CPU_Move_Byte_Word/specs/move_semantics_bw.md.
 * Both correctly excluded by these masks (dest mode fixed at 000).
 */
#define AM_CPU_OPCODE_MOVE_B_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_B_DN_DN_MATCH ((uint16_t)0x1000u)
#define AM_CPU_OPCODE_MOVE_W_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_W_DN_DN_MATCH ((uint16_t)0x3000u)

/*
 * MOVE.L (An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the CPU Architecture milestone's FIRST memory-addressing-
 * mode instruction - every instruction decoded before this Release
 * (R0008-R0024) operated purely on registers. Reuses MOVE's own
 * dest-reg/dest-mode/src-mode/src-reg field layout (R0008) exactly:
 * only the SOURCE mode field now varies (010 = Address Register
 * Indirect, instead of 000 = Data Register Direct) - the destination
 * remains Dn-direct-only, this project's own consistent scope choice.
 *
 *   MOVE.L (An),Dn: 0010 DDD 000 010 AAA
 *
 * Ground-truth-verified (Musashi 68000 core's own opcode table,
 * `move 8 ai d 0001...010000...`, the source mode field's own `010`
 * value cross-checked against the source register's own adjacent
 * position) and independently confirmed against a well-known concrete
 * opcode: `MOVE.L #imm,D0 = 0x203C` decodes under this exact same
 * field layout as dest_reg=000, dest_mode=000, src_mode=111 (the
 * immediate marker), src_reg=100 - matching the documented value
 * precisely. `AM_CPU_OPCODE_MOVE_L_AI_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_L_AI_DN_MATCH = 0x2010` (source mode 010 at
 * bits 5-3). Verified: MOVE.L (A0),D1 = 0x2210 (0x2210 & 0xF1F8 ==
 * 0x2010).
 *
 * *** A7 IS NOT A PHYSICAL ENTRY IN cpu->a[] (see am_cpu_get_a7 above,
 * R0022) - it is aliased to usp/ssp. This is the FIRST instruction
 * whose own source register field (bits 2-0) can select A7 as an
 * address register for indirect addressing, and a naive `cpu->a[reg]`
 * read would be an out-of-bounds array access when reg==7 (cpu->a[]
 * only holds 7 entries, A0-A6). handle_move_l_ai_dn therefore reads
 * the source address through a small private helper
 * (read_address_register, am_cpu.c) that resolves A7 via
 * am_cpu_get_a7 instead of indexing cpu->a[] directly - the same
 * aliasing every future addressing-mode instruction using an An
 * register field will also need to apply. See
 * releases/R0025_CPU_Move_Address_Register_Indirect/specs/move_ai_semantics.md.
 *
 * No adjacency hazard: MOVE's own destination-mode-001 (MOVEA)
 * exclusion (R0008) is unaffected - this match only changes the
 * SOURCE mode field, destination mode remains fixed at 000. CMPM's
 * own fixed-mode-001 marker lives in a completely different top
 * nibble (1011, CMP/EOR's own) - no relationship to MOVE's own
 * opcode space (top nibble 0010 for .L) at all.
 *
 * CCR: identical shape to MOVE.L Dn,Dn (R0008) - N/Z data-dependent
 * from the fetched value, V/C unconditionally cleared, X unaffected.
 * The VALUE now comes from Memory instead of directly from a
 * register, but the flag-setting rule itself is unchanged.
 */
#define AM_CPU_OPCODE_MOVE_L_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_L_AI_DN_MATCH ((uint16_t)0x2010u)

/*
 * MOVE.L Dn,(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): the reverse direction of R0025's own MOVE.L (An),Dn - the
 * first instruction whose DESTINATION is Memory rather than a
 * register, and the first MOVE handler to itself call
 * am_memory_write32 (R0022's BSR was the project's own first
 * handler-initiated Memory write; this is MOVE's own first).
 *
 *   MOVE.L Dn,(An): 0010 AAA 010 000 SSS
 *
 * Same general MOVE field layout as always (R0008): here the
 * DESTINATION's own register field (bits 11-9) selects An (since the
 * destination mode, bits 8-6, is 010 = Address Register Indirect
 * instead of 000 = Dn direct), and the SOURCE mode/register (bits
 * 5-3/2-0) remain fixed at 000 = Dn direct, exactly mirroring
 * R0025's own match with destination and source roles swapped.
 * `AM_CPU_OPCODE_MOVE_L_DN_AI_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_L_DN_AI_MATCH = 0x2080`. Verified:
 * MOVE.L D0,(A1) = 0x2280 (0x2280 & 0xF1F8 == 0x2080).
 *
 * A7 aliasing (see AM_CPU_OPCODE_MOVE_L_AI_DN_MASK's own doc comment
 * above) applies identically here, now on the DESTINATION'S own
 * register field - handle_move_l_dn_ai reuses read_address_register
 * unchanged, the same helper deliberately built for exactly this kind
 * of reuse.
 *
 * The write is attempted BEFORE any cpu field is touched (value and
 * address are both computed into local variables first) - the same
 * non-partial-update discipline every prior handler-initiated write
 * has honored (R0022's BSR). am_memory_write32 itself checks bounds
 * before writing any byte, so a failed write never partially modifies
 * Memory either - confirmed by reading its own implementation, not
 * assumed.
 *
 * No adjacency hazard: destination-mode-001 (MOVEA, "MOVE.L Dn,An")
 * is a different, already-excluded value (R0008's own fact, reused
 * directly - this match's own destination mode is fixed at 010, not
 * 001). Source-mode-010 (a memory-to-memory "MOVE.L (An),(An)" form)
 * is also excluded - this match's own source mode remains fixed at
 * 000, unaffected by which destination mode is used.
 *
 * CCR: identical shape to MOVE.L Dn,Dn and MOVE.L (An),Dn - N/Z
 * data-dependent from the MOVED value (computed from the source
 * register, same as always), V/C unconditionally cleared, X
 * unaffected - the destination being Memory instead of a register
 * does not change which value the flags are computed from. See
 * releases/R0026_CPU_Move_To_Address_Register_Indirect/specs/move_dn_ai_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_L_DN_AI_MATCH ((uint16_t)0x2080u)

/*
 * MOVE.B (An),Dn / MOVE.W (An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0025's own byte/word "second wave"
 * - completes plain Address Register Indirect's own read side at
 * every MOVE size, the same .L-first/.B-W-second pattern MOVE Dn,Dn
 * (R0008/R0009) and every arithmetic mnemonic (ADD/SUB/CMP) already
 * established.
 *
 *   MOVE.B (An),Dn: 0001 DDD 000 010 AAA
 *   MOVE.W (An),Dn: 0011 DDD 000 010 AAA
 *
 * Same general MOVE field layout as always (R0008), same destination-
 * Dn/source-An-indirect role assignment as R0025's own MOVE.L (An),Dn,
 * only the size nibble (bits 15-12) changes, exactly mirroring how
 * MOVE.B/W Dn,Dn (R0009) related to MOVE.L Dn,Dn (R0008). Derived by
 * substituting the byte (0001) and word (0011) size markers into
 * R0025's own already-verified formula - the same bit-layout algebra
 * R0025 used, not a fresh derivation from scratch.
 *
 * Ground-truth note: Musashi's own opcode-table generator groups MOVE
 * rows by DESTINATION addressing class first; when the destination is
 * Dn direct (matching this instruction), it only names two specific
 * source-restricted rows ("d d" = Dn,Dn, our own R0009; "d a" = An
 * direct source, our own excluded "MOVE.L An,Dn" case) and folds every
 * OTHER source addressing mode - including Address Register Indirect
 * - into one general "d ." catch-all handler that decodes the actual
 * source mode at runtime. There is no separately-named Musashi row for
 * "(An),Dn" specifically at any size; this project's own per-opcode
 * dispatch table (ADR-0007) is deliberately more granular than
 * Musashi's own handler-generation grouping, choosing one row per
 * exact opcode pattern rather than one row per handler-generation
 * family. The `010` source-mode value used here is confirmed to be a
 * legal instance living inside that general "d ." row's own wildcarded
 * source-mode field, cross-checked against R0025's own already-frozen
 * MOVE.L (An),Dn encoding (0x2010) and R0026's own already-frozen
 * MOVE.L Dn,(An) encoding (0x2080, which Musashi DOES name explicitly
 * as "ai d" - dest=Address-Register-Indirect, src=Dn direct - the
 * mirror-image direction of this Release's own instruction).
 *
 * `AM_CPU_OPCODE_MOVE_B_AI_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_B_AI_DN_MATCH = 0x1010`. Verified: MOVE.B
 * (A0),D1 = 0x1210 (0x1210 & 0xF1F8 == 0x1010).
 * `AM_CPU_OPCODE_MOVE_W_AI_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH = 0x3010`. Verified: MOVE.W
 * (A0),D1 = 0x3210 (0x3210 & 0xF1F8 == 0x3010).
 *
 * A7 aliasing (see AM_CPU_OPCODE_MOVE_L_AI_DN_MASK's own doc comment)
 * applies identically here - both handlers reuse read_address_register
 * unchanged, exactly as R0025's own MOVE.L (An),Dn already does.
 *
 * The project's FIRST byte-granular Memory read: am_memory_read8 is a
 * new primitive (added this Release, mirroring am_memory_read16/32's
 * own shape) - MOVE.W (An),Dn reuses the already-existing
 * am_memory_read16 unchanged.
 *
 * Two-sided partial-width write, the same idiom MOVE.B/W Dn,Dn (R0009)
 * established: the fetched byte/word value is written into the
 * destination Dn's own low bits only, its stale upper bits preserved
 * untouched - the reverse of R0025's own MOVE.L (An),Dn, which always
 * overwrites the full 32-bit register since there are no "upper bits"
 * left over at that width.
 *
 * No adjacency hazard: MOVE's own destination-mode-001 (MOVEA)
 * exclusion (R0008) is unaffected - this match only changes the SOURCE
 * mode field, destination mode remains fixed at 000. Source-mode-001
 * (Address Register Direct, "MOVE.B/W An,Dn") is a different,
 * still-excluded value, proven by dedicated regression tests at both
 * sizes, the same non-hazard R0025's own MOVE.L (An),Dn already
 * established at long size.
 *
 * CCR: identical shape to MOVE.B/W Dn,Dn (R0009) and MOVE.L (An),Dn
 * (R0025) - N/Z reflect the fetched value at its own narrow width
 * (never the full 32-bit register), V/C unconditionally cleared, X
 * unaffected. See
 * releases/R0027_CPU_Move_Address_Register_Indirect_Byte_Word/specs/move_ai_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_B_AI_DN_MATCH ((uint16_t)0x1010u)
#define AM_CPU_OPCODE_MOVE_W_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_W_AI_DN_MATCH ((uint16_t)0x3010u)

/*
 * MOVE.B Dn,(An) / MOVE.W Dn,(An) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0026's own byte/word "second wave"
 * - completes the full read/write x byte/word/long matrix for plain
 * Address Register Indirect MOVE (R0025 .L read, R0026 .L write, R0027
 * .B/.W read, this Release .B/.W write).
 *
 *   MOVE.B Dn,(An): 0001 AAA 010 000 SSS
 *   MOVE.W Dn,(An): 0011 AAA 010 000 SSS
 *
 * Same general MOVE field layout as always (R0008), same destination-
 * An-indirect/source-Dn role assignment as R0026's own MOVE.L Dn,(An),
 * only the size nibble changes - derived by substituting the byte
 * (0001) and word (0011) size markers into R0026's own already-
 * verified formula, the same algebra R0027 used for the read
 * direction.
 *
 * Ground-truth note: unlike R0027's own (An),Dn direction (which has
 * no specifically-named Musashi row - see
 * AM_CPU_OPCODE_MOVE_B_AI_DN_MASK's own doc comment above for the full
 * account of that research finding), this Dn,(An) direction genuinely
 * IS named explicitly in Musashi's own opcode-table generator: rows
 * `move 8 ai d 0001...010000...` and `move 16 ai d 0011...010000...`
 * (dest class "ai" = Address Register Indirect, source restricted to
 * "d" = Data Register Direct) decode, with wildcards zeroed, to
 * exactly the values below - directly confirming both the encoding
 * and, retroactively, R0026's own already-frozen MOVE.L Dn,(An)
 * encoding (0x2080) at the row's long-size sibling.
 *
 * `AM_CPU_OPCODE_MOVE_B_DN_AI_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_B_DN_AI_MATCH = 0x1080`. Verified: MOVE.B
 * D0,(A1) = 0x1280 (0x1280 & 0xF1F8 == 0x1080).
 * `AM_CPU_OPCODE_MOVE_W_DN_AI_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_W_DN_AI_MATCH = 0x3080`. Verified: MOVE.W
 * D0,(A1) = 0x3280 (0x3280 & 0xF1F8 == 0x3080).
 *
 * A7 aliasing (see AM_CPU_OPCODE_MOVE_L_AI_DN_MASK's own doc comment)
 * applies identically here, on the DESTINATION'S own register field -
 * both handlers reuse read_address_register unchanged, exactly as
 * R0026's own MOVE.L Dn,(An) already does.
 *
 * Both handlers extract only the source Dn's own low byte/word (the
 * "widen-for-flags-only" idiom's read side, MOVE.B/W Dn,Dn's own,
 * R0009) and write EXACTLY that many bytes to Memory via the already-
 * existing am_memory_write8 (R0027)/am_memory_write16 (R0004) - no new
 * Memory primitive is needed this Release, unlike R0027's own read
 * side. Unlike the destination-register case (R0027), Memory has no
 * "stale bits" to preserve: the byte/word write fully determines every
 * byte it touches, so there is no two-sided partial-width idiom here,
 * only the source-side narrowing.
 *
 * The write is attempted BEFORE any cpu field is touched (value and
 * address are both computed into local variables first) - the same
 * non-partial-update discipline every prior handler-initiated write
 * has honored (R0022's BSR, R0026's own MOVE.L Dn,(An)).
 *
 * No adjacency hazard: destination-mode-001 (MOVEA) is a different,
 * already-excluded value (R0008's own fact) - this match's own
 * destination mode is fixed at 010, not 001. Source-mode-010 (memory-
 * to-memory) is also excluded - source mode remains fixed at 000,
 * unaffected by destination mode. MOVEA.B does not exist on real
 * hardware at all (R0009's own finding) - irrelevant here regardless,
 * since destination is Memory via indirect addressing, not An itself.
 *
 * CCR: identical shape to MOVE.B/W Dn,Dn (R0009) and MOVE.L Dn,(An)
 * (R0026) - N/Z data-dependent from the MOVED value at its own narrow
 * width, V/C unconditionally cleared, X unaffected. See
 * releases/R0028_CPU_Move_To_Address_Register_Indirect_Byte_Word/specs/move_dn_ai_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_B_DN_AI_MATCH ((uint16_t)0x1080u)
#define AM_CPU_OPCODE_MOVE_W_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_W_DN_AI_MATCH ((uint16_t)0x3080u)

/*
 * MOVE.L (An)+,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the CPU Architecture milestone's first Address Register
 * Indirect with Postincrement instruction - a genuinely new addressing
 * mode, not another size/direction of the plain-indirect mechanism
 * R0025-R0028 already completed. Deliberately scoped to `.L` only,
 * read direction only, mirroring R0025's own "long first" pattern for
 * a brand-new mechanism.
 *
 *   MOVE.L (An)+,Dn: 0010 DDD 000 011 AAA
 *
 * Same general MOVE field layout as always (R0008), same destination-
 * Dn role as R0025's own MOVE.L (An),Dn - only the source mode value
 * changes, from 010 (plain indirect) to 011 (indirect with
 * postincrement). `AM_CPU_OPCODE_MOVE_L_PI_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_L_PI_DN_MATCH = 0x2018` - derived by
 * incrementing R0025's own already-verified match (0x2010) by exactly
 * 0x0008, the raw bit-value of flipping the source mode field's own
 * low bit from 010 to 011 (bits 5-3, so a one-step mode increment adds
 * 2^3 = 8 to the 16-bit value) - not a fresh derivation, the same
 * bit-position algebra R0026/R0027/R0028 each reused from R0025's own
 * formula. Verified: MOVE.L (A0)+,D1 = 0x2218 (0x2218 & 0xF1F8 ==
 * 0x2018).
 *
 * Ground-truth note: Musashi's own opcode-table generator names a
 * "pi d" row explicitly, but - per R0027's own established citation
 * discipline (col1 = DESTINATION class, col2 = SOURCE restriction) -
 * that row names "MOVE.L Dn,(An)+" (postincrement DESTINATION, a
 * future write-side Release's own territory), not this instruction.
 * `MOVE.L (An)+,Dn` (postincrement as SOURCE, destination fixed at Dn
 * direct) has no specifically-named row, exactly like R0025's own
 * `MOVE.L (An),Dn` - it lives inside the general `move 32 d .` row,
 * whose own legend (`A+-DXWLdxI`) explicitly lists `+` as a legal
 * source addressing choice when the destination is Dn direct,
 * confirming postincrement is a legal instance of that row's own
 * wildcarded source-mode field.
 *
 * *** THE FIRST INSTRUCTION THAT WRITES BACK TO AN OPCODE-SELECTED
 * ADDRESS REGISTER. Every prior addressing-mode instruction
 * (R0025-R0028) only ever READ an An register's own value via
 * read_address_register; none of them ever needed to WRITE a new
 * value back into whichever An the opcode's own register field
 * selects (BSR/RTS, R0022, always wrote specifically to A7 via
 * am_cpu_set_a7 directly - never to an opcode-decoded register). A
 * naive `cpu->a[reg] = new_value` write would be an out-of-bounds
 * array write when reg==7, the write-side mirror of R0025's own
 * read-side risk. A new private helper, write_address_register
 * (am_cpu.c), resolves this the same way read_address_register
 * resolves reads: reg==7 goes through am_cpu_set_a7, otherwise
 * cpu->a[reg] is written directly. Deliberately built now, the
 * concrete first instance of a certain future need - every future
 * addressing mode that modifies its own An (predecrement, and any
 * future auto-indexing form) will reuse this helper rather than
 * re-deriving the A7 write-back case each time.
 *
 * *** ORDER OF OPERATIONS, THE DEFINING FACT OF THIS INSTRUCTION:
 * the address used for the Memory read is An's value BEFORE any
 * increment - the register is incremented by 4 (the operand's own
 * size in bytes, for `.L`) ONLY AFTER a successful read, mirroring
 * this project's own established non-partial-update discipline: value
 * and address are both computed into locals, the read is attempted,
 * and ONLY on success are cpu->d[] and the address register (via
 * write_address_register) both updated. On a failed read, cpu is
 * completely unmodified - the address register is explicitly NOT
 * incremented, even though real 68000 hardware's own exact fault-time
 * register state is a deeper question this project's Functional
 * Accuracy classification (not Cycle-Accurate) does not model.
 *
 * *** DEFERRED TO A FUTURE `.B` RELEASE: on real MC68000 hardware,
 * when the address register being postincremented is A7 AND the
 * operand size is BYTE, the increment is 2 instead of 1 (keeping the
 * stack pointer word-aligned - a well-known, real hardware quirk).
 * This Release is `.L`-only, where the increment is uniformly 4
 * regardless of which register is used (A7 included) - the byte-size
 * A7 exception does not yet apply and must be handled explicitly when
 * `MOVE.B (An)+,Dn` is eventually implemented, not silently
 * generalized from this Release's own uniform-4 shape.
 *
 * No adjacency hazard: source-mode-011 is structurally distinct from
 * mode-010 (R0025's own already-real MOVE.L (An),Dn) and mode-001
 * (still-excluded MOVE.L An,Dn) - MASK=0xF1F8 fixes the complete
 * 3-bit source-mode field, so no re-derivation is needed, only
 * re-statement. A dedicated regression test confirms R0025's own real
 * opcode (mode 010) is unaffected by this Release's own new row - the
 * project's own first "two sibling addressing-mode rows coexist
 * correctly" proof, not merely "a not-yet-implemented shape is still
 * rejected."
 *
 * CCR: identical shape to MOVE.L (An),Dn (R0025) - N/Z data-dependent
 * from the fetched value, V/C unconditionally cleared, X unaffected.
 * See
 * releases/R0029_CPU_Move_Postincrement/specs/move_pi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_L_PI_DN_MATCH ((uint16_t)0x2018u)

/*
 * MOVE.L Dn,(An)+ (Motorola MC68000 Family Programmer's Reference
 * Manual): the reverse direction of R0029's own MOVE.L (An)+,Dn - the
 * destination is Memory (via An, postincremented after the write)
 * rather than a register. Combines R0026's own write-path discipline
 * (handler-initiated Memory write, non-partial-update on failure)
 * with R0029's own write_address_register helper, reused unchanged -
 * a pure combination of two already-proven pieces, introducing no new
 * mechanism of its own, the same "no new mechanism" shape R0028
 * already demonstrated for the plain-indirect matrix's own final
 * combination.
 *
 *   MOVE.L Dn,(An)+: 0010 AAA 011 000 SSS
 *
 * Same general MOVE field layout as always (R0008): destination mode
 * `011` (postincrement) replaces R0026's own `010` (plain indirect) -
 * the mirror-image substitution of R0029's own read-side change.
 * `AM_CPU_OPCODE_MOVE_L_DN_PI_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_L_DN_PI_MATCH = 0x20C0`. Verified: MOVE.L
 * D0,(A1)+ = 0x22C0 (0x22C0 & 0xF1F8 == 0x20C0).
 *
 * Ground-truth note: unlike R0029's own read-direction match (which
 * had no specifically-named Musashi row - see
 * AM_CPU_OPCODE_MOVE_L_PI_DN_MASK's own doc comment above), this
 * write direction genuinely IS named explicitly: `move 32 pi d
 * 0010...011000...` decodes, with wildcards zeroed, to exactly
 * `0x20C0` - directly confirming this Release's own encoding, the
 * same correctly-named-row situation R0028 already found for the
 * plain-indirect write direction relative to R0027's own read
 * direction.
 *
 * Order of operations, reapplied from R0026's own write-path
 * discipline: value and address (An's CURRENT value, via
 * read_address_register) are both computed into locals BEFORE the
 * write is attempted; only on a successful write is the address
 * register incremented by 4 (via write_address_register, A7-aware).
 * On a failed write, cpu is left completely unmodified - the address
 * register is explicitly NOT incremented, matching R0029's own
 * failure posture on the read side.
 *
 * No adjacency hazard: destination-mode-011 is structurally distinct
 * from mode-010 (R0026's own already-real MOVE.L Dn,(An)) and
 * mode-001 (MOVEA, already excluded) - MASK=0xF1F8 fixes the complete
 * 3-bit destination-mode field. A dedicated regression test confirms
 * R0026's own real opcode continues to decode correctly, unaffected
 * by this Release's own new row - the write-side mirror of R0029's
 * own non-collision proof.
 *
 * CCR: identical shape to MOVE.L Dn,(An) (R0026) and MOVE.L (An)+,Dn
 * (R0029) - N/Z data-dependent from the moved value, V/C
 * unconditionally cleared, X unaffected. See
 * releases/R0030_CPU_Move_Postincrement_Write/specs/move_dn_pi_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_L_DN_PI_MATCH ((uint16_t)0x20C0u)

/*
 * MOVE.B (An)+,Dn / MOVE.W (An)+,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0029's own byte/word "second wave"
 * - completes Postincrement addressing's own read side at every MOVE
 * size, mirroring how R0027 completed plain indirect's own read side
 * after R0025's long-only start.
 *
 *   MOVE.B (An)+,Dn: 0001 DDD 000 011 AAA
 *   MOVE.W (An)+,Dn: 0011 DDD 000 011 AAA
 *
 * Derived by substituting the byte/word size markers into R0029's own
 * already-verified `.L` formula - the same algebra R0027 used for
 * plain indirect. `AM_CPU_OPCODE_MOVE_B_PI_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_B_PI_DN_MATCH = 0x1018`. Verified: MOVE.B
 * (A0)+,D1 = 0x1218 (0x1218 & 0xF1F8 == 0x1018).
 * `AM_CPU_OPCODE_MOVE_W_PI_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_W_PI_DN_MATCH = 0x3018`. Verified: MOVE.W
 * (A0)+,D1 = 0x3218 (0x3218 & 0xF1F8 == 0x3018).
 *
 * Ground-truth note: like R0029's own `.L` direction, neither size has
 * a specifically-named Musashi row - both live inside the general
 * `move 8 d .`/`move 16 d .` catch-all rows, whose own legend
 * (`A+-DXWLdxI`) lists `+` as a legal source addressing choice.
 *
 * *** THE REAL MC68000 A7 BYTE-SIZE POSTINCREMENT EXCEPTION,
 * IMPLEMENTED HERE FOR THE FIRST TIME (deferred explicitly in R0029's
 * and R0030's own docs, three times now - this is where it is finally
 * closed, not deferred a fourth time): on real hardware, A7 must
 * always remain even (word-aligned) - byte-sized postincrement of A7
 * increments by 2, not 1, so the stack pointer never becomes odd.
 * Every other register (A0-A6) always increments by exactly 1 for a
 * byte operand, with no exception. WORD size needs NO exception at
 * all: its own increment (2) is already even regardless of register,
 * identical to what A7's own byte-size exception produces - the
 * exception is specific to BYTE, not "any narrow width." A new
 * private helper, `postincrement_byte_amount(reg)`, returns 2 for
 * `reg == 7` and 1 otherwise; handle_move_w_pi_dn does not need it and
 * hardcodes its own flat +2, matching R0029's/R0030's own established
 * style of not abstracting a computation that has no actual
 * conditional in it.
 *
 * A7 aliasing (see AM_CPU_OPCODE_MOVE_L_AI_DN_MASK's own doc comment)
 * applies on both the read AND write-back side, exactly as R0029's
 * own `.L` form already established - both handlers reuse
 * read_address_register and write_address_register unchanged.
 *
 * Order of operations, reapplied from R0029: the address used for the
 * Memory read is An's value BEFORE any increment; the register is
 * incremented ONLY AFTER a successful read. On a failed read, cpu is
 * completely unmodified - the address register is NOT incremented.
 *
 * Two-sided partial-width write on the destination side (R0009's own
 * idiom, reused as R0027 already did): the fetched byte/word value is
 * written into only the destination Dn's own low bits; the stale
 * upper bits survive untouched.
 *
 * No adjacency hazard: source-mode-011 is distinct from mode-010
 * (R0027's own already-real MOVE.B/W (An),Dn) and mode-001 (still-
 * excluded MOVE.B/W An,Dn) at both sizes - MASK=0xF1F8 fixes the
 * complete 3-bit source-mode field. Dedicated regression tests at
 * both sizes confirm R0027's own real opcodes remain unaffected by
 * this Release's own new rows, mirroring R0029's own non-collision
 * proof.
 *
 * CCR: identical shape to MOVE.B/W (An),Dn (R0027) and MOVE.L
 * (An)+,Dn (R0029) - N/Z reflect the fetched value at its own narrow
 * width, V/C unconditionally cleared, X unaffected. See
 * releases/R0031_CPU_Move_Postincrement_Byte_Word/specs/move_pi_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_B_PI_DN_MATCH ((uint16_t)0x1018u)
#define AM_CPU_OPCODE_MOVE_W_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_W_PI_DN_MATCH ((uint16_t)0x3018u)

/*
 * MOVE.B Dn,(An)+ / MOVE.W Dn,(An)+ (Motorola MC68000 Family
 * Programmer's Reference Manual): R0030's own byte/word "second wave"
 * - completes the FULL read/write x byte/word/long matrix for
 * Postincrement addressing (R0029 .L read, R0030 .L write, R0031
 * .B/.W read, this Release .B/.W write).
 *
 *   MOVE.B Dn,(An)+: 0001 AAA 011 000 SSS
 *   MOVE.W Dn,(An)+: 0011 AAA 011 000 SSS
 *
 * Derived by substituting the byte/word size markers into R0030's own
 * already-verified `.L` formula (0x20C0) - the same algebra R0031
 * used for the read direction. `AM_CPU_OPCODE_MOVE_B_DN_PI_MASK =
 * 0xF1F8`, `AM_CPU_OPCODE_MOVE_B_DN_PI_MATCH = 0x10C0`. Verified:
 * MOVE.B D0,(A1)+ = 0x12C0 (0x12C0 & 0xF1F8 == 0x10C0).
 * `AM_CPU_OPCODE_MOVE_W_DN_PI_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_W_DN_PI_MATCH = 0x30C0`. Verified: MOVE.W
 * D0,(A1)+ = 0x32C0 (0x32C0 & 0xF1F8 == 0x30C0).
 *
 * Ground-truth note: like R0030's own `.L` direction, both sizes
 * genuinely ARE explicitly named by Musashi's own generator: `move 8
 * pi d 0001...011000...` and `move 16 pi d 0011...011000...` decode,
 * with wildcards zeroed, to exactly these values.
 *
 * *** THE A7 BYTE-SIZE EXCEPTION, REAPPLIED ON THE WRITE-BACK SIDE:
 * handle_move_b_dn_pi reuses R0031's own postincrement_byte_amount
 * unchanged, now on the DESTINATION register - the first REUSE (not
 * re-derivation) of that helper, confirming it was built generally
 * enough. handle_move_w_dn_pi hardcodes its own flat +2, exactly as
 * handle_move_w_pi_dn (R0031) already does - word needs no exception
 * at all, regardless of which side (read or write) the postincrement
 * happens on.
 *
 * This Release introduces no new mechanism of its own: a pure
 * combination of R0030's own write-path discipline, R0028's own
 * source-side narrowing (extract Dn's own low byte/word), and R0031's
 * own postincrement_byte_amount, all reused unchanged - the same "no
 * new mechanism" shape R0028 and R0030 each already demonstrated for
 * their own matrix-completing combinations.
 *
 * No adjacency hazard: destination-mode-011 is distinct from
 * mode-010 (R0028's own already-real MOVE.B/W Dn,(An)) and mode-001
 * (MOVEA, already excluded) at both sizes.
 *
 * CCR: identical shape to MOVE.B/W Dn,(An) (R0028) and MOVE.L
 * Dn,(An)+ (R0030) - N/Z data-dependent from the moved value at its
 * own narrow width, V/C unconditionally cleared, X unaffected. See
 * releases/R0032_CPU_Move_Postincrement_Write_Byte_Word/specs/move_dn_pi_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_B_DN_PI_MATCH ((uint16_t)0x10C0u)
#define AM_CPU_OPCODE_MOVE_W_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_W_DN_PI_MATCH ((uint16_t)0x30C0u)

/*
 * MOVE.L -(An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the CPU Architecture milestone's first Address Register
 * Indirect with Predecrement instruction - a genuinely new addressing
 * mode, distinct from Postincrement (R0029-R0032) despite sharing the
 * same underlying helpers. Deliberately scoped to `.L` only, read
 * direction only, mirroring R0025's and R0029's own "long first, new
 * mechanism in isolation" pattern.
 *
 *   MOVE.L -(An),Dn: 0010 DDD 000 100 AAA
 *
 * Same general MOVE field layout as always (R0008), same destination-
 * Dn role as R0025's own MOVE.L (An),Dn - only the source mode value
 * changes, to `100` (Address Register Indirect with Predecrement).
 * `AM_CPU_OPCODE_MOVE_L_PD_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_L_PD_DN_MATCH = 0x2020`. Verified: MOVE.L
 * -(A0),D1 = 0x2220 (0x2220 & 0xF1F8 == 0x2020).
 *
 * Ground-truth note: like postincrement's own read direction (R0029),
 * this has no specifically-named Musashi row - it lives inside the
 * general `move 32 d .` catch-all row, whose own legend
 * (`A+-DXWLdxI`) lists `-` as a legal source addressing choice. The
 * mode value `100` itself is independently confirmed via Musashi's
 * own explicitly-named `pd` family (`move 8/16/32 pd d/a/.`, all
 * consistently using mode `100`), which names the OPPOSITE direction
 * (`MOVE.L Dn,-(An)`, a future write-side Release's own territory) -
 * the same citation-precision discipline R0027 and R0029 each already
 * established.
 *
 * *** DECREMENT-BEFORE-ACCESS: THE DEFINING FACT OF PREDECREMENT,
 * THE MIRROR IMAGE OF POSTINCREMENT'S OWN ACCESS-BEFORE-INCREMENT
 * (R0029). Real MC68000 semantics compute the effective address by
 * subtracting the operand's own size from An FIRST, then use that NEW
 * (already-decremented) value as the address for the actual Memory
 * access - the opposite order from postincrement, which always reads
 * at An's own CURRENT value and only updates An afterward. Getting
 * this order backwards (using the OLD address, then decrementing) is
 * an easy, believable mistake precisely because it looks like a
 * trivial variant of postincrement's own already-frozen shape -
 * verified with a dedicated test using DISTINCT poison values at the
 * ORIGINAL and NEW (decremented) addresses, the same discipline
 * R0029's own order-of-operations test already established for the
 * opposite direction.
 *
 * `read_address_register`/`write_address_register` (R0025/R0029) are
 * both reused unchanged: `read_address_register` resolves An's own
 * CURRENT value first; the new (decremented) address is computed into
 * a local; the Memory read is attempted AT THE NEW ADDRESS; only on
 * success are both `cpu->d[]` and the address register (via
 * `write_address_register`, now holding the DECREMENTED value)
 * committed. On a failed read, cpu is completely unmodified - the
 * address register is NOT decremented, matching the same non-partial-
 * update discipline every prior handler-initiated Memory access has
 * honored, even though real hardware's own decrement conceptually
 * precedes the access.
 *
 * *** DEFERRED TO A FUTURE `.B` RELEASE, NOT ASSUMED TO REUSE R0031's
 * OWN HELPER: the real MC68000 A7 byte-size exception applies to
 * predecrement too (A7 decrements by 2, not 1, for a byte operand,
 * staying word-aligned) - but this is `.L`-only, where the decrement
 * is uniformly 4 regardless of register, so the exception does not
 * yet apply. When implemented, it will need a FRESH, distinctly-named
 * helper (NOT a reuse of R0031's own `postincrement_byte_amount`,
 * even though the two functions would compute an identical magnitude)
 * - calling a function named for the opposite mechanism from a
 * predecrement handler would read as a copy-paste error at the call
 * site, undermining the "no magic, explainable behavior" principle
 * (Manifest Sec 4.2) even where the value happens to be correct.
 *
 * No adjacency hazard: source-mode-100 is structurally distinct from
 * mode-010 (R0025's own already-real MOVE.L (An),Dn), mode-011
 * (R0029's own already-real MOVE.L (An)+,Dn), and mode-001 (still-
 * excluded MOVE.L An,Dn) - MASK=0xF1F8 fixes the complete 3-bit
 * source-mode field. Dedicated regression tests confirm BOTH prior
 * sibling opcodes (R0025's and R0029's own) remain unaffected by this
 * Release's own new row - the first time this project checks
 * non-collision against TWO already-real sibling rows at once, not
 * just one.
 *
 * CCR: identical shape to MOVE.L (An),Dn (R0025) and MOVE.L (An)+,Dn
 * (R0029) - N/Z data-dependent from the fetched value, V/C
 * unconditionally cleared, X unaffected. See
 * releases/R0033_CPU_Move_Predecrement/specs/move_pd_dn_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_L_PD_DN_MATCH ((uint16_t)0x2020u)

/*
 * MOVE.L Dn,-(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): the reverse direction of R0033's own MOVE.L -(An),Dn -
 * destination is Memory (via An, predecremented BEFORE the write)
 * rather than a register. Combines R0026's own write-path discipline
 * with R0033's own decrement-before-access ordering, applied here to
 * a write instead of a read - introduces no new mechanism of its own,
 * the same "no new mechanism" shape R0030 already demonstrated for
 * postincrement's own write direction.
 *
 *   MOVE.L Dn,-(An): 0010 AAA 100 000 SSS
 *
 * Same general MOVE field layout as always (R0008): destination mode
 * `100` (predecrement) replaces R0026's own `010` (plain indirect) -
 * the mirror-image substitution of R0033's own read-side change.
 * `AM_CPU_OPCODE_MOVE_L_DN_PD_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_L_DN_PD_MATCH = 0x2100`. Verified: MOVE.L
 * D0,-(A1) = 0x2300 (0x2300 & 0xF1F8 == 0x2100).
 *
 * Ground-truth note: unlike R0033's own read-direction match (which
 * had no specifically-named Musashi row), this write direction
 * genuinely IS named explicitly: `move 32 pd d 0010...100000...`
 * decodes, with wildcards zeroed, to exactly `0x2100` - directly
 * confirming this Release's own encoding, the same correctly-named-
 * row situation R0030 already found for the plain-indirect write
 * direction relative to R0029's own read direction, and R0032 found
 * for postincrement's own write direction relative to R0031.
 *
 * DECREMENT-BEFORE-ACCESS, reapplied to the write side: the new
 * (already-decremented) address is computed first, via
 * `read_address_register` (R0025) minus 4, and IS the address the
 * write happens at - never the old address. Value and the new address
 * are both computed into locals before the write is attempted; only
 * on success are both the address register (via `write_address_
 * register`, R0029, now holding the decremented value) committed. On
 * a failed write, cpu AND memory are both left completely unmodified
 * - the address register is NOT decremented, the same dual-atomicity
 * requirement R0030 first established for postincrement's own write
 * side, reapplied here.
 *
 * No adjacency hazard: destination-mode-100 is distinct from mode-010
 * (R0026's own already-real MOVE.L Dn,(An)) and mode-011 (R0030's own
 * already-real MOVE.L Dn,(An)+) and mode-001 (MOVEA, already
 * excluded) - MASK=0xF1F8 fixes the complete 3-bit destination-mode
 * field. Dedicated regression tests confirm BOTH prior sibling
 * opcodes remain unaffected by this Release's own new row - the
 * write-side mirror of R0033's own dual non-collision proof.
 *
 * CCR: identical shape to MOVE.L Dn,(An) (R0026) and MOVE.L Dn,(An)+
 * (R0030) - N/Z data-dependent from the moved value, V/C
 * unconditionally cleared, X unaffected. See
 * releases/R0034_CPU_Move_Predecrement_Write/specs/move_dn_pd_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_L_DN_PD_MATCH ((uint16_t)0x2100u)

/*
 * MOVE.B -(An),Dn / MOVE.W -(An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0033's own byte/word "second wave"
 * - completes Predecrement addressing's own read side at every MOVE
 * size, mirroring how R0031 completed postincrement's own read side.
 *
 *   MOVE.B -(An),Dn: 0001 DDD 000 100 AAA
 *   MOVE.W -(An),Dn: 0011 DDD 000 100 AAA
 *
 * Derived by substituting the byte/word size markers into R0033's own
 * already-verified `.L` formula - the same algebra R0031 used for
 * postincrement. `AM_CPU_OPCODE_MOVE_B_PD_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_B_PD_DN_MATCH = 0x1020`. Verified: MOVE.B
 * -(A0),D1 = 0x1220 (0x1220 & 0xF1F8 == 0x1020).
 * `AM_CPU_OPCODE_MOVE_W_PD_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_W_PD_DN_MATCH = 0x3020`. Verified: MOVE.W
 * -(A0),D1 = 0x3220 (0x3220 & 0xF1F8 == 0x3020).
 *
 * Ground-truth note: like R0033's own `.L` direction, neither size has
 * a specifically-named Musashi row - both live inside the general
 * `move 8 d .`/`move 16 d .` catch-all rows, whose own legend
 * (`A+-DXWLdxI`) lists `-` as a legal source addressing choice.
 *
 * *** THE REAL MC68000 A7 BYTE-SIZE PREDECREMENT EXCEPTION,
 * IMPLEMENTED HERE FOR THE FIRST TIME, WITH ITS OWN FRESH HELPER (NOT
 * A REUSE OF R0031's postincrement_byte_amount, per R0033's own
 * explicit reasoning - see AM_CPU_OPCODE_MOVE_L_PD_DN_MASK's own doc
 * comment above): on real hardware, A7 must always remain even
 * (word-aligned), so a byte-sized predecrement of A7 decrements by 2,
 * not 1 - every other register (A0-A6) always decrements by exactly
 * 1. WORD size needs NO exception: its own decrement (2) is already
 * even regardless of register. A new private helper,
 * `predecrement_byte_amount(reg)`, computes an identical MAGNITUDE to
 * R0031's own `postincrement_byte_amount` (2 for `reg==7`, 1
 * otherwise) but is deliberately its own, separately-named function -
 * calling a function named for the opposite mechanism from a
 * predecrement handler would read as a copy-paste error at the call
 * site, undermining the "no magic, explainable behavior" principle
 * (Manifest Sec 4.2) even where the value happens to be correct.
 * handle_move_w_pd_dn hardcodes its own flat -2, matching
 * handle_move_w_pi_dn's own established style.
 *
 * A7 aliasing applies on both the read AND write-back side, exactly
 * as R0033's own `.L` form already established - both handlers reuse
 * `read_address_register`/`write_address_register` unchanged.
 *
 * Decrement-before-access, reapplied: the new (already-decremented)
 * address is computed first and is the address the Memory read
 * happens at. On a failed read, cpu is completely unmodified - the
 * address register is NOT decremented.
 *
 * Two-sided partial-width write on the destination side (R0009's own
 * idiom, reused as R0031 already did): the fetched byte/word value is
 * written into only the destination Dn's own low bits; the stale
 * upper bits survive untouched.
 *
 * No adjacency hazard: source-mode-100 is distinct from mode-010
 * (R0027's own already-real MOVE.B/W (An),Dn) and mode-011 (R0031's
 * own already-real MOVE.B/W (An)+,Dn) and mode-001 (still-excluded
 * MOVE.B/W An,Dn) at both sizes - MASK=0xF1F8 fixes the complete
 * 3-bit source-mode field. Dedicated regression tests at both sizes
 * confirm BOTH prior sibling opcodes remain unaffected by this
 * Release's own new rows.
 *
 * CCR: identical shape to MOVE.B/W (An),Dn (R0027) and MOVE.L
 * -(An),Dn (R0033) - N/Z reflect the fetched value at its own narrow
 * width, V/C unconditionally cleared, X unaffected. See
 * releases/R0035_CPU_Move_Predecrement_Byte_Word/specs/move_pd_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_B_PD_DN_MATCH ((uint16_t)0x1020u)
#define AM_CPU_OPCODE_MOVE_W_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_W_PD_DN_MATCH ((uint16_t)0x3020u)

/*
 * MOVE.B Dn,-(An) / MOVE.W Dn,-(An) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0034's own byte/word "second wave"
 * - completes the FULL read/write x byte/word/long matrix for
 * Predecrement addressing (R0033 .L read, R0034 .L write, R0035
 * .B/.W read, this Release .B/.W write) - and, combined with the
 * already-complete plain-indirect (R0025-R0028) and postincrement
 * (R0029-R0032) matrices, completes the full matrix for EVERY
 * addressing-mode mechanism this project has built so far.
 *
 *   MOVE.B Dn,-(An): 0001 AAA 100 000 SSS
 *   MOVE.W Dn,-(An): 0011 AAA 100 000 SSS
 *
 * Derived by substituting the byte/word size markers into R0034's own
 * already-verified `.L` formula (0x2100) - the same algebra R0035
 * used for the read direction. `AM_CPU_OPCODE_MOVE_B_DN_PD_MASK =
 * 0xF1F8`, `AM_CPU_OPCODE_MOVE_B_DN_PD_MATCH = 0x1100`. Verified:
 * MOVE.B D0,-(A1) = 0x1300 (0x1300 & 0xF1F8 == 0x1100).
 * `AM_CPU_OPCODE_MOVE_W_DN_PD_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_W_DN_PD_MATCH = 0x3100`. Verified: MOVE.W
 * D0,-(A1) = 0x3300 (0x3300 & 0xF1F8 == 0x3100).
 *
 * Ground-truth note: unlike R0035's own read direction, both sizes
 * genuinely ARE explicitly named by Musashi's own generator: `move 8
 * pd d 0001...100000...` and `move 16 pd d 0011...100000...` decode,
 * with wildcards zeroed, to exactly these values.
 *
 * *** THE A7 BYTE-SIZE EXCEPTION, REAPPLIED ON THE WRITE-BACK SIDE:
 * handle_move_b_dn_pd reuses R0035's own predecrement_byte_amount
 * unchanged, now on the DESTINATION register - the write-side reuse,
 * mirroring R0032's own reuse of postincrement_byte_amount.
 * handle_move_w_dn_pd hardcodes its own flat -2, exactly as
 * handle_move_w_pd_dn (R0035) already does.
 *
 * This Release introduces no new mechanism of its own: a pure
 * combination of R0034's own write-path discipline, R0028's own
 * source-side narrowing, and R0035's own predecrement_byte_amount,
 * all reused unchanged - the same "no new mechanism" shape R0028,
 * R0030, R0032, and R0034 each already demonstrated for their own
 * matrix-completing combinations.
 *
 * No adjacency hazard: destination-mode-100 is distinct from
 * mode-010 (R0028's own already-real MOVE.B/W Dn,(An)) and mode-011
 * (R0032's own already-real MOVE.B/W Dn,(An)+) and mode-001 (MOVEA/
 * reserved, already excluded) at both sizes. Dedicated regression
 * tests confirm BOTH prior sibling opcodes remain unaffected by this
 * Release's own new rows.
 *
 * CCR: identical shape to MOVE.B/W Dn,(An) (R0028) and MOVE.L
 * Dn,-(An) (R0034) - N/Z data-dependent from the moved value at its
 * own narrow width, V/C unconditionally cleared, X unaffected. See
 * releases/R0036_CPU_Move_Predecrement_Write_Byte_Word/specs/move_dn_pd_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_B_DN_PD_MATCH ((uint16_t)0x1100u)
#define AM_CPU_OPCODE_MOVE_W_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_W_DN_PD_MATCH ((uint16_t)0x3100u)

/*
 * MOVE.L (d16,An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the project's FIRST Address Register Indirect with
 * Displacement instruction - a genuinely new addressing-mode
 * mechanism, distinct from plain indirect/postincrement/predecrement
 * (R0025-R0036), all of which fully complete their own read/write x
 * byte/word/long matrices via An alone with no extension word.
 *
 *   MOVE.L (d16,An),Dn: 0010 DDD 000 101 AAA, followed by a second
 *   16-bit extension word holding a SIGNED displacement.
 *
 * Derived by substituting source mode 101 for R0025's own already-
 * verified source mode 010 (0x2010) - the same "increment source mode
 * by (new-old)*8" algebra R0029 (mode 011) and R0033 (mode 100) each
 * already used. `AM_CPU_OPCODE_MOVE_L_DI_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_L_DI_DN_MATCH = 0x2028`. Verified TWO
 * independent ways: (1) algebraically, 0x2010 + (0b101-0b010)*8 =
 * 0x2010 + 0x18 = 0x2028; (2) by directly decoding Musashi's own
 * opcode-table source (`m68k_in.c`), confirming the row `move 32 di d`
 * (`0010...101000...`) - per R0027's own established naming-
 * convention finding, this row's own column order is
 * col1=DESTINATION addressing class, col2=SOURCE restriction, so `di
 * d` actually names MOVE.L Dn,(d16,An) (a FUTURE write-direction
 * release's own territory, mirroring R0033's own read-direction
 * situation relative to R0034's named write row) - NOT this Release's
 * own read direction. This Release's own direction has no
 * specifically-named row; it lives inside the general `move 32 d .`
 * catch-all row (`0010...000......`, legend `A+-DXWLdxI`), whose own
 * lowercase `d` legend letter confirms displacement addressing is a
 * legal SOURCE choice at this size - the same catch-all-row situation
 * R0025/R0029/R0033 each already found for their own read directions.
 *
 * PC ADVANCEMENT: unlike every prior addressing-mode instruction so
 * far (opcode word only, pc+=2), this instruction consumes a SECOND
 * word - the displacement - so pc+=4. The extension-word-reading
 * mechanism itself is NOT new: it reuses the exact am_memory_read16-
 * at-pc-plus-2 primitive and non-partial-update-on-failure discipline
 * BRA (R0020), Bcc (R0021), and DBcc (R0024) already established -
 * only the DOWNSTREAM USE of the fetched word is new (an address-
 * computation addend, not a branch-target offset).
 *
 * SIGN-EXTENSION: the displacement is a genuinely new arithmetic fact
 * for an addressing-mode handler - postincrement/predecrement's own
 * deltas (R0031/R0035) are small FIXED unsigned constants (1/2/4),
 * never a signed, data-dependent 16-bit field. handle_move_l_di_dn
 * sign-extends the raw extension word to int32_t (matching handle_
 * bra's own int8_t/int16_t sign-extension idiom) before widening
 * through int64_t to add to An's own 32-bit value and truncating back
 * to uint32_t - the same wraparound-safe widen-add-truncate idiom
 * handle_bra already established, avoiding signed-overflow UB.
 *
 * TWO SEQUENTIAL FALLIBLE MEMORY READS, for the first time in one
 * handler: the extension-word read (at pc+2) and the effective-
 * address read (at An+displacement) are each independently fallible.
 * On EITHER failure, cpu is left completely unmodified - pc is NOT
 * advanced even if the extension word was already successfully read,
 * since nothing is committed to cpu until BOTH reads succeed. Two
 * distinct failure tests are required (one per failure point),
 * extending the established non-partial-update discipline to a
 * two-step fallible operation for the first time.
 *
 * A7 ALIASING: An is only READ (via read_address_register, reused
 * unchanged), never written back - Displacement addressing has NO
 * auto-modifying side effect, so there is no new A7-specific
 * exception to implement (unlike postincrement/predecrement's own
 * byte-size -2/+2 exceptions). read_address_register's own existing
 * usp/ssp aliasing is the only A7 fact that applies here.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5, not assumed.
 * ADR-0005 (CPU-Memory interaction) is unaffected - both Memory reads
 * go through the same am_memory_read16/read32 primitives every prior
 * Release already uses. ADR-0007 (opcode dispatch table) is
 * unaffected - one more MASK/MATCH row, one handler. The extension-
 * word-as-address-computation-input pattern is a new DATA-FLOW role
 * for an already-proven mechanism (extension-word reading), not a new
 * subsystem relationship or dispatch shape - the 32nd consecutive
 * Release reaching a "no new ADR" determination.
 *
 * CCR: identical shape to MOVE.L (An),Dn (R0025) - N/Z data-dependent
 * from the fetched value, V/C unconditionally cleared, X unaffected.
 * See releases/R0037_CPU_Move_Displacement/specs/move_di_dn_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_L_DI_DN_MATCH ((uint16_t)0x2028u)

/*
 * MOVE.L Dn,(d16,An) (Motorola MC68000 Family Programmer's Reference
 * Manual): the reverse direction of R0037's own MOVE.L (d16,An),Dn -
 * the destination is Memory (at An+displacement) instead of a
 * register, mirroring R0025->R0026's own "read direction first, write
 * direction second" pattern for every prior addressing-mode mechanism.
 *
 *   MOVE.L Dn,(d16,An): 0010 AAA 101 000 SSS, followed by a second
 *   16-bit extension word holding a SIGNED displacement.
 *
 * Derived two ways: (1) substituting DESTINATION mode 101 for R0034's
 * own already-verified destination mode 100 (0x2100) - a dest-mode
 * step is worth (2^6)=0x40 per unit (NOT 0x8, which is only correct
 * for the SOURCE-mode field R0037's own formula used - this distinction
 * matters and was re-derived carefully, not pattern-matched blindly):
 * 0x2100 + (0b101-0b100)*0x40 = 0x2140. (2) directly decoding
 * Musashi's own raw opcode-table row `move 32 di d`
 * (`0010...101000...`, fetched directly per R0037's own established
 * discipline) - per R0027's own column-order finding, `di d` names
 * col1=DESTINATION(di=displacement), col2=SOURCE(d=Dn direct), i.e.
 * EXACTLY this direction, genuinely explicitly named this time (unlike
 * R0037's own unnamed read direction) - decoding its bits with a
 * concrete register example reproduces 0x2140 exactly, confirming (1)
 * independently. `AM_CPU_OPCODE_MOVE_L_DN_DI_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_L_DN_DI_MATCH = 0x2140`. Verified: MOVE.L
 * D0,(4,A1) = 0x2340 (0x2340 & 0xF1F8 == 0x2140).
 *
 * No new mechanism: a pure combination of R0026's own handler-
 * initiated write-path discipline (value/address computed into
 * locals, write attempted, cpu touched only on success) and R0037's
 * own extension-word-read-then-sign-extend-then-add computation, now
 * applied to compute the DESTINATION address instead of the source -
 * confirmed explicitly during Gate 0, the same "first vs mirror"
 * finding R0026/R0030/R0034 each already reached for their own
 * mechanism's write-direction release.
 *
 * Two sequential fallible Memory operations, reapplied with the
 * SECOND one now a WRITE instead of a read: the extension-word read
 * (at pc+2) and the effective-address WRITE (am_memory_write32) are
 * each independently fallible. On EITHER failure, cpu AND memory are
 * both left completely unmodified - pc is NOT advanced even if the
 * extension word was already read, since nothing commits until BOTH
 * operations succeed.
 *
 * An is only READ (read_address_register, reused unchanged) to
 * compute the destination address - never written back, exactly as
 * R0037's own read direction already established for Displacement
 * addressing's own lack of an auto-modifying side effect.
 *
 * No adjacency hazard, and a three-sibling non-collision proof:
 * destination-mode-101 is distinct from mode-010 (R0026's own
 * already-real MOVE.L Dn,(An)), mode-011 (R0030's own already-real
 * MOVE.L Dn,(An)+), and mode-100 (R0034's own already-real
 * MOVE.L Dn,-(An)) - the second three-sibling check in this project,
 * after R0037's own read-direction one.
 *
 * CCR: identical shape to MOVE.L Dn,(An) (R0026) - N/Z data-dependent
 * from the moved value, V/C unconditionally cleared, X unaffected. See
 * releases/R0038_CPU_Move_Displacement_Write/specs/move_dn_di_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_L_DN_DI_MATCH ((uint16_t)0x2140u)

/*
 * MOVE.B (d16,An),Dn / MOVE.W (d16,An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0037's own byte/word "second wave"
 * - Displacement addressing's own read direction at narrow widths.
 *
 *   MOVE.B (d16,An),Dn: 0001 DDD 000 101 AAA
 *   MOVE.W (d16,An),Dn: 0011 DDD 000 101 AAA
 * each followed by a second 16-bit displacement extension word,
 * exactly as R0037's own `.L` form.
 *
 * Derived by substituting the byte/word size markers into R0037's own
 * already-verified `.L` formula (0x2028) - the same algebra R0027/
 * R0031/R0035 each used for their own mechanism's byte/word read
 * waves. `AM_CPU_OPCODE_MOVE_B_DI_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_B_DI_DN_MATCH = 0x1028`. Verified: MOVE.B
 * (4,A0),D1 = 0x1228 (0x1228 & 0xF1F8 == 0x1028).
 * `AM_CPU_OPCODE_MOVE_W_DI_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_W_DI_DN_MATCH = 0x3028`. Verified: MOVE.W
 * (4,A0),D1 = 0x3228 (0x3228 & 0xF1F8 == 0x3028).
 *
 * Ground-truth note: like R0037's own `.L` direction, neither byte nor
 * word size has a specifically-named Musashi row for THIS direction -
 * both live inside the general `move 8 d .`/`move 16 d .` catch-all
 * rows (fetched directly, per the now-established discipline),
 * legend `A+-DXWLdxI` confirming displacement (`d`) as a legal source
 * choice at both sizes. The WRITE direction genuinely IS explicitly
 * named at both sizes (`move 8 di d`/`move 16 di d`) - a future
 * Release's own territory, mirroring R0038's own `.L` write direction.
 *
 * No new mechanism: a THREE-way combination of already-proven pieces,
 * confirmed explicitly during Gate 0 - R0037's own extension-word-
 * read-then-sign-extend-then-add computation (reused unchanged),
 * R0027's own am_memory_read8 / R0004's own am_memory_read16 (reused
 * unchanged, no new Memory primitive), and R0009's own two-sided
 * partial-width write idiom (the fetched byte/word value is written
 * into only the destination Dn's own low bits, stale upper bits
 * preserved) - the first Release to jointly exercise all three, but
 * none of the three themselves is new. Unlike R0027's own byte-size
 * second wave (which introduced am_memory_read8 for the first time)
 * or R0031's own (which introduced the A7 byte-size exception),
 * Displacement addressing has NO A7 exception at any width (An is
 * only ever read, confirmed R0037/R0038) and no new Memory primitive
 * is needed here (am_memory_read8 already exists since R0027) - so
 * this "first byte-sized Release in its own family" genuinely
 * introduces nothing new, a fact reasoned through explicitly rather
 * than assumed either way.
 *
 * Two sequential fallible Memory reads, reapplied at narrow widths:
 * the extension-word read (at pc+2) and the effective-address read
 * (am_memory_read8/read16) are each independently fallible, exactly
 * as R0037's own `.L` form already established.
 *
 * No adjacency hazard, and a three-sibling non-collision proof at
 * each size: source-mode-101 is distinct from mode-010 (R0027's own
 * already-real MOVE.B/W (An),Dn), mode-011 (R0031's own already-real
 * MOVE.B/W (An)+,Dn), and mode-100 (R0035's own already-real
 * MOVE.B/W -(An),Dn) - the third and fourth three-sibling checks in
 * this project (one per size).
 *
 * CCR: identical shape to MOVE.B/W (An),Dn (R0027) and MOVE.L
 * (d16,An),Dn (R0037) - N/Z reflect the fetched value at its own
 * narrow width, V/C unconditionally cleared, X unaffected. See
 * releases/R0039_CPU_Move_Displacement_Byte_Word/specs/move_di_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_B_DI_DN_MATCH ((uint16_t)0x1028u)
#define AM_CPU_OPCODE_MOVE_W_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_W_DI_DN_MATCH ((uint16_t)0x3028u)

/*
 * MOVE.B Dn,(d16,An) / MOVE.W Dn,(d16,An) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0038's own byte/word "second wave"
 * - Displacement addressing's own write direction at narrow widths.
 * Completes the FULL read/write x byte/word/long matrix for
 * Displacement addressing (R0037 .L read, R0038 .L write, R0039 .B/.W
 * read, this Release .B/.W write) - the FOURTH addressing-mode
 * mechanism to reach this state, after plain indirect, postincrement,
 * and predecrement.
 *
 *   MOVE.B Dn,(d16,An): 0001 AAA 101 000 SSS
 *   MOVE.W Dn,(d16,An): 0011 AAA 101 000 SSS
 * each followed by a second 16-bit displacement extension word.
 *
 * Derived by substituting the byte/word size markers into R0038's own
 * already-verified `.L` write formula (0x2140) - the same algebra
 * R0028/R0032/R0036 each used for their own mechanism's write-
 * direction byte/word waves. `AM_CPU_OPCODE_MOVE_B_DN_DI_MASK =
 * 0xF1F8`, `AM_CPU_OPCODE_MOVE_B_DN_DI_MATCH = 0x1140`. Verified:
 * MOVE.B D0,(4,A1) = 0x1340 (0x1340 & 0xF1F8 == 0x1140).
 * `AM_CPU_OPCODE_MOVE_W_DN_DI_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_W_DN_DI_MATCH = 0x3140`. Verified: MOVE.W
 * D0,(4,A1) = 0x3340 (0x3340 & 0xF1F8 == 0x3140).
 *
 * Ground-truth note: like R0038's own `.L` direction, both sizes
 * genuinely ARE explicitly named by Musashi's own generator (fetched
 * directly during R0039's own Gate 0 research): `move 8 di d
 * 0001...101000...` and `move 16 di d 0011...101000...` decode, with
 * wildcards zeroed, to exactly these values.
 *
 * No new mechanism: a three-way combination, confirmed explicitly -
 * R0038's own extension-word-read-then-sign-extend-then-add
 * computation applied to the destination address (reused unchanged),
 * `am_memory_write8`/`write16` (R0028/R0004, reused unchanged, no new
 * Memory primitive), and R0028's own source-side narrowing idiom (the
 * source Dn's own low byte/word is written, full register otherwise
 * untouched). The same "does this byte-sized wave need new machinery"
 * question R0039 already answered NO for the read direction applies
 * identically here: no A7 exception exists for Displacement addressing
 * at any width or direction (confirmed R0037/R0038/R0039), and
 * `am_memory_write8` already exists since R0028 - reasoned through
 * explicitly, not assumed from R0039's own recent finding alone.
 *
 * Two sequential fallible Memory operations, the second now a WRITE:
 * the extension-word read (at pc+2) and the effective-address WRITE
 * are each independently fallible, reapplying R0038's own discipline
 * at narrower widths.
 *
 * No adjacency hazard, and a three-sibling non-collision proof at
 * each size: destination-mode-101 is distinct from mode-010 (R0028's
 * own already-real MOVE.B/W Dn,(An)), mode-011 (R0032's own already-
 * real MOVE.B/W Dn,(An)+), and mode-100 (R0036's own already-real
 * MOVE.B/W Dn,-(An)) - the fifth and sixth three-sibling checks in
 * this project.
 *
 * CCR: identical shape to MOVE.B/W Dn,(An) (R0028) and MOVE.L
 * Dn,(d16,An) (R0038) - N/Z data-dependent from the moved value at
 * its own narrow width, V/C unconditionally cleared, X unaffected.
 * See releases/R0040_CPU_Move_Displacement_Write_Byte_Word/specs/move_dn_di_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_B_DN_DI_MATCH ((uint16_t)0x1140u)
#define AM_CPU_OPCODE_MOVE_W_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_W_DN_DI_MATCH ((uint16_t)0x3140u)

/*
 * MOVE.L (d8,An,Xn),Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): the project's FIFTH addressing-mode mechanism -
 * Address Register Indirect with Index (8-Bit Displacement), MC68000
 * mode 110. Establishes the mechanism first at `.L` size, read
 * direction (mirroring R0025/R0029/R0033/R0037's own "establish the
 * mechanism first" pattern for every prior mechanism).
 *
 *   MOVE.L (d8,An,Xn),Dn: 0010 DDD 000 110 AAA, followed by a second
 *   16-bit "brief format" extension word.
 *
 * Derived by substituting source mode 110 for R0037's own already-
 * verified source mode 101 (0x2028) - the same "increment source mode
 * by (new-old)*8" algebra R0029/R0033/R0037 each already used:
 * 0x2028 + (0b110-0b101)*8 = 0x2030. `AM_CPU_OPCODE_MOVE_L_IX_DN_MASK
 * = 0xF1F8`, `AM_CPU_OPCODE_MOVE_L_IX_DN_MATCH = 0x2030`. Verified
 * TWO independent ways: (1) the algebra above; (2) directly decoding
 * Musashi's own raw opcode-table row `move 32 ix a`/`move 32 ix .`
 * (source mode wildcarded via the general `move 32 d .` catch-all's
 * own legend, whose lowercase `x` letter - immediately following the
 * `d` letter Displacement addressing already confirmed, R0025-R0037 -
 * confirms Indexed addressing as a legal source at this size); the
 * genuinely EXPLICITLY-named row at this mode, `move 32 ix d
 * 0010...110000...`, names the WRITE direction (a future Release's
 * own territory), decoding - per R0027's own column-order finding -
 * to 0x2180, independently confirming the dest-mode-step arithmetic
 * (0x2140 + 0x40 = 0x2180, R0038's own corrected step size for the
 * destination-mode field) rather than this Release's own read
 * direction.
 *
 * *** THE BRIEF EXTENSION WORD - GENUINELY NEW MACHINERY, unlike
 * every prior addressing-mode Release's own extension word: this is
 * the FIRST extension word whose own BITS must be decoded into
 * multiple sub-fields, rather than read as one atomic signed value
 * (Displacement's own d16 extension word, R0037-R0040, is always a
 * single 16-bit signed quantity). Verified against BOTH the Motorola
 * PRM's own prose description AND Musashi's own `m68ki_get_ea_ix`
 * decode function (`m68kcpu.h`, the `CPU_TYPE_IS_010_LESS` branch -
 * the one applicable to this project's own real-hardware MC68000/A500
 * target, NOT the 68020+ full-extension-format branches, which this
 * project deliberately does not implement):
 *
 *   bit 15:    index register type (0 = Dn, 1 = An)
 *   bits 14-12: index register number (0-7)
 *   bit 11:    index size (0 = sign-extend the register's own low
 *              16 bits to 32; 1 = use the register's own full 32-bit
 *              value unchanged)
 *   bits 10-8: unused/reserved on real MC68000 (these become a
 *              SCALE field on 68020+ only - explicitly out of scope,
 *              matching Musashi's own 010-or-less branch, which does
 *              not even inspect these bits)
 *   bits 7-0:  signed 8-bit displacement
 *
 * Effective address = An (the base, via read_address_register,
 * unchanged) + Xn (the index register's own value, sign-extended per
 * its own size bit, via read_address_register when index_is_an, or a
 * direct cpu->d[] read otherwise) + sign-extend(d8). All three terms
 * are summed via the same int64_t-widen-then-truncate idiom
 * handle_bra (R0020) and handle_move_l_di_dn (R0037) already
 * established, extended here to a THREE-term sum instead of two.
 *
 * A7 ALIASING ON BOTH REGISTER ROLES: the base register (An) is read
 * via read_address_register exactly as every prior addressing-mode
 * Release's own base register is - A7 resolves to usp/ssp, verified.
 * NEW THIS RELEASE: the INDEX register can ALSO be A7 (Xn is not
 * restricted to A0-A6) - read_address_register is reused UNCHANGED
 * for this role too (it is already register-number-agnostic, proven
 * by construction, not by coincidence), and this is verified with its
 * own dedicated test distinct from the base-register A7 tests -
 * real 68000 hardware has no special stack-alignment concern for an
 * address register used as a plain INDEX value (unlike auto-
 * modifying postincrement/predecrement's own write-back), confirmed
 * by the absence of any such handling in Musashi's own decode logic
 * above.
 *
 * Two sequential fallible Memory reads (extension word, then
 * effective address), reapplying R0037's own two-step-fallible-read
 * discipline unchanged.
 *
 * No adjacency hazard, and the project's FIRST FOUR-sibling non-
 * collision proof: source-mode-110 is distinct from mode-010 (R0025),
 * mode-011 (R0029), mode-100 (R0033), and mode-101 (R0037) - all four
 * already-real sibling rows, plus mode-001 (still-excluded An direct).
 *
 * CCR: identical shape to MOVE.L (An),Dn (R0025) and MOVE.L
 * (d16,An),Dn (R0037) - N/Z data-dependent from the fetched value,
 * V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5. ADR-0005
 * (CPU-Memory interaction) is unaffected - the same am_memory_read16/
 * read32 primitives. ADR-0007 (opcode dispatch table) is unaffected -
 * one more row, one non-branching-on-DISPATCH handler (the internal
 * index_is_an/index_is_long conditionals are ordinary instruction
 * DATA FLOW, not opcode SELECTION - the same category of internal
 * branching resolve_conditional_branch/resolve_dbcc already exercise
 * without violating ADR-0007, which governs how handlers are SELECTED,
 * not what a selected handler's own body may compute). The extension-
 * word-sub-field-decoding pattern is new INSTRUCTION SEMANTICS
 * complexity, not a new architectural boundary - the 36th consecutive
 * Release reaching a "no new ADR" determination. See
 * releases/R0041_CPU_Move_Indexed/specs/move_ix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_L_IX_DN_MATCH ((uint16_t)0x2030u)

/*
 * MOVE.L Dn,(d8,An,Xn) (Motorola MC68000 Family Programmer's
 * Reference Manual): the reverse of R0041's own MOVE.L (d8,An,Xn),Dn
 * - the destination is Memory (at An+Xn+d8) instead of a register,
 * mirroring R0025->R0026's own "read direction first, write direction
 * second" pattern, now applied to Indexed addressing.
 *
 *   MOVE.L Dn,(d8,An,Xn): 0010 AAA 110 000 SSS, followed by the same
 *   brief-format extension word R0041 already established.
 *
 * Derived two ways: (1) substituting DESTINATION mode 110 for R0038's
 * own already-verified destination mode 101 (0x2140) - a dest-mode
 * step is worth 0x40 per unit (R0038's own corrected step size):
 * 0x2140 + (0b110-0b101)*0x40 = 0x2180. (2) directly decoding
 * Musashi's own raw opcode-table row `move 32 ix d`
 * (`0010...110000...`) - per R0027's own column-order finding, `ix d`
 * names col1=DESTINATION(ix=indexed), col2=SOURCE(d=Dn direct), i.e.
 * EXACTLY this direction, genuinely explicitly named (this
 * cross-check was already performed during R0041's own Gate 0
 * research and is reused here, re-verified rather than re-derived
 * from scratch). `AM_CPU_OPCODE_MOVE_L_DN_IX_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_L_DN_IX_MATCH = 0x2180`. Verified: MOVE.L
 * D0,(4,A1,D2.L) = 0x2380 (0x2380 & 0xF1F8 == 0x2180).
 *
 * No new mechanism: a pure combination of R0026's own handler-
 * initiated write-path discipline and R0041's own brief-extension-
 * word-decode-plus-three-term-sum computation, now applied to compute
 * the DESTINATION address instead of the source - confirmed
 * explicitly during Gate 0, the same "first vs mirror" finding
 * R0026/R0030/R0034/R0038/R0040 each already reached for their own
 * mechanism's write-direction release, now a sixth time.
 *
 * Two sequential fallible Memory operations, the second now a WRITE:
 * the extension-word read (at pc+2) and the effective-address WRITE
 * (am_memory_write32) are each independently fallible - cpu AND
 * memory both left completely unmodified on either failure.
 *
 * The base register (An) and index register (Xn) are both only READ
 * (read_address_register, reused unchanged for both roles exactly as
 * R0041 already established) - neither is written back.
 *
 * No adjacency hazard, and a non-collision proof against FOUR already-
 * real destination-mode siblings: mode-010 (R0026), mode-011 (R0030),
 * mode-100 (R0034), and mode-101 (R0038) - the write-direction mirror
 * of R0041's own four-sibling read-direction proof.
 *
 * CCR: identical shape to MOVE.L Dn,(An) (R0026) - N/Z data-dependent
 * from the moved value, V/C unconditionally cleared, X unaffected.
 * See releases/R0042_CPU_Move_Indexed_Write/specs/move_dn_ix_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_L_DN_IX_MATCH ((uint16_t)0x2180u)

/*
 * MOVE.B (d8,An,Xn),Dn / MOVE.W (d8,An,Xn),Dn (Motorola MC68000
 * Family Programmer's Reference Manual): R0041's own byte/word "read
 * wave" - Indexed addressing's own read direction at narrow widths.
 *
 *   MOVE.B (d8,An,Xn),Dn: 0001 DDD 000 110 AAA
 *   MOVE.W (d8,An,Xn),Dn: 0011 DDD 000 110 AAA
 * each followed by the same brief-format extension word R0041 already
 * established.
 *
 * Derived by substituting the byte/word size markers into R0041's own
 * already-verified `.L` formula (0x2030) - the same simple top-nibble
 * substitution R0027/R0031/R0035/R0039 each already used for their own
 * mechanism's byte/word waves (NOT the dest/source-mode-field step
 * arithmetic R0038 had to correct - a different, simpler kind of
 * substitution, kept deliberately distinct).
 * `AM_CPU_OPCODE_MOVE_B_IX_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_B_IX_DN_MATCH = 0x1030`. Verified: MOVE.B
 * (4,A0,D1.L),D2 = 0x1430 (0x1430 & 0xF1F8 == 0x1030).
 * `AM_CPU_OPCODE_MOVE_W_IX_DN_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_W_IX_DN_MATCH = 0x3030`. Verified: MOVE.W
 * (4,A0,D1.L),D2 = 0x3430 (0x3430 & 0xF1F8 == 0x3030).
 *
 * Ground-truth note: like R0041's own `.L` direction, neither byte
 * nor word size has a specifically-named Musashi row for THIS
 * direction - both live inside the general `move 8 d .`/`move 16 d .`
 * catch-all rows, legend `A+-DXWLdxI` confirming Indexed addressing
 * (`x`) as a legal source choice at both sizes. The WRITE direction
 * genuinely IS explicitly named at both sizes (`move 8 ix d
 * 0001...110000...`/`move 16 ix d 0011...110000...`, decoding to
 * 0x1180/0x3180) - a future Release's own territory, mirroring
 * R0042's own `.L` write direction.
 *
 * No new mechanism: a FOUR-way combination of already-proven pieces,
 * confirmed explicitly during Gate 0 rather than assumed from R0039's
 * own same-shaped (but DIFFERENT mechanism) precedent - R0041's own
 * extension-word-decode-plus-three-term-sum computation (reused
 * unchanged), `am_memory_read8`/R0004's own `am_memory_read16`
 * (reused unchanged, no new Memory primitive), and R0009's own
 * two-sided partial-width write idiom (the fetched byte/word value is
 * written into only the destination Dn's own low bits). No A7
 * exception applies to Indexed addressing at any width or register
 * role (confirmed R0041/R0042), so nothing new is needed here either.
 *
 * Two sequential fallible Memory reads, reapplied at narrow widths,
 * exactly as R0041's own `.L` form already established.
 *
 * No adjacency hazard, and a FOUR-sibling non-collision proof at each
 * size (against the BYTE/WORD-size sibling set, distinct from R0041's
 * own `.L`-size sibling set): source-mode-110 is distinct from
 * mode-010 (R0027's own already-real `MOVE.B/W (An),Dn`), mode-011
 * (R0031's own already-real `MOVE.B/W (An)+,Dn`), mode-100 (R0035's
 * own already-real `MOVE.B/W -(An),Dn`), and mode-101 (R0039's own
 * already-real `MOVE.B/W (d16,An),Dn`).
 *
 * CCR: identical shape to `MOVE.B/W (An),Dn` (R0027) and
 * `MOVE.L (d8,An,Xn),Dn` (R0041) - N/Z reflect the fetched value at
 * its own narrow width, V/C unconditionally cleared, X unaffected.
 * See releases/R0043_CPU_Move_Indexed_Byte_Word/specs/move_ix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_B_IX_DN_MATCH ((uint16_t)0x1030u)
#define AM_CPU_OPCODE_MOVE_W_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_W_IX_DN_MATCH ((uint16_t)0x3030u)

/*
 * MOVE.B Dn,(d8,An,Xn) / MOVE.W Dn,(d8,An,Xn) (Motorola MC68000
 * Family Programmer's Reference Manual): R0042's own byte/word "write
 * wave" - Indexed addressing's own write direction at narrow widths.
 * Completes the FULL read/write x byte/word/long matrix for Indexed
 * addressing (R0041 .L read, R0042 .L write, R0043 .B/.W read, this
 * Release .B/.W write) - the FIFTH addressing-mode mechanism to reach
 * this state, after plain indirect, postincrement, predecrement, and
 * Displacement.
 *
 *   MOVE.B Dn,(d8,An,Xn): 0001 AAA 110 000 SSS
 *   MOVE.W Dn,(d8,An,Xn): 0011 AAA 110 000 SSS
 * each followed by the same brief-format extension word R0041 already
 * established.
 *
 * Derived by substituting the byte/word size markers into R0042's own
 * already-verified `.L` write formula (0x2180) - the same algebra
 * R0028/R0032/R0036/R0040 each used for their own mechanism's write-
 * direction byte/word waves. `AM_CPU_OPCODE_MOVE_B_DN_IX_MASK =
 * 0xF1F8`, `AM_CPU_OPCODE_MOVE_B_DN_IX_MATCH = 0x1180`. Verified:
 * MOVE.B D0,(4,A1,D2.L) = 0x1380 (0x1380 & 0xF1F8 == 0x1180).
 * `AM_CPU_OPCODE_MOVE_W_DN_IX_MASK = 0xF1F8`,
 * `AM_CPU_OPCODE_MOVE_W_DN_IX_MATCH = 0x3180`. Verified: MOVE.W
 * D0,(4,A1,D2.L) = 0x3380 (0x3380 & 0xF1F8 == 0x3180).
 *
 * Ground-truth note: like R0042's own `.L` direction, both sizes
 * genuinely ARE explicitly named by Musashi's own generator (already
 * fetched and confirmed during R0041's/R0043's own Gate 0 research,
 * reused here, re-verified rather than re-derived from scratch):
 * `move 8 ix d 0001...110000...`/`move 16 ix d 0011...110000...`
 * decode, with wildcards zeroed, to exactly these values.
 *
 * No new mechanism: a combination of R0028's own source-side
 * narrowing write idiom and R0042's own extension-word-decode-plus-
 * three-term-sum computation (applied to the destination address),
 * confirmed explicitly during Gate 0 - no new Memory primitive
 * (`am_memory_write8` exists since R0028) and no A7 exception at any
 * width, role, or direction for Indexed addressing (confirmed
 * R0041-R0043). The sixth "byte/word write wave" Release in this
 * project (after R0028/R0032/R0036/R0040), each independently
 * confirming "no new mechanism" for its own mechanism.
 *
 * Two sequential fallible Memory operations, the second now a WRITE,
 * reapplied at narrow widths exactly as R0042's own `.L` form already
 * established.
 *
 * No adjacency hazard, and a FOUR-sibling non-collision proof at each
 * size (the write-direction byte/word sibling set, distinct from
 * R0043's own read-direction byte/word set): destination-mode-110 is
 * distinct from mode-010 (R0028's own already-real
 * `MOVE.B/W Dn,(An)`), mode-011 (R0032's own already-real
 * `MOVE.B/W Dn,(An)+`), mode-100 (R0036's own already-real
 * `MOVE.B/W Dn,-(An)`), and mode-101 (R0040's own already-real
 * `MOVE.B/W Dn,(d16,An)`).
 *
 * CCR: identical shape to `MOVE.B/W Dn,(An)` (R0028) and
 * `MOVE.L Dn,(d8,An,Xn)` (R0042) - N/Z data-dependent from the moved
 * value at its own narrow width, V/C unconditionally cleared, X
 * unaffected. See
 * releases/R0044_CPU_Move_Indexed_Write_Byte_Word/specs/move_dn_ix_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_B_DN_IX_MATCH ((uint16_t)0x1180u)
#define AM_CPU_OPCODE_MOVE_W_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVE_W_DN_IX_MATCH ((uint16_t)0x3180u)

/*
 * MOVE.L (xxx).W,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the project's SIXTH addressing-mode mechanism - Absolute
 * Short, MC68000 mode 111 with register-field sub-selector 000.
 * Establishes the mechanism first at `.L` size, read direction
 * (mirroring every prior mechanism's own "establish first" pattern).
 * The FIRST addressing mode with NO base or index register at all -
 * the 16-bit extension word's own sign-extended value directly IS the
 * effective address.
 *
 *   MOVE.L (xxx).W,Dn: 0010 DDD 000 111 000, followed by a single
 *   16-bit extension word holding the SIGNED absolute address.
 *
 * *** A NEW MASK SHAPE: unlike every prior addressing-mode row (mode
 * 010 through 110), whose own low 3 bits (the An/Xn register field)
 * were always WILDCARDED, this mode's own low 3 bits are a SUB-MODE
 * SELECTOR (000 = absolute short, 001 = absolute long, 010/011 =
 * PC-relative forms, 100 = immediate) - a FIXED part of the pattern,
 * not a variable register. `AM_CPU_OPCODE_MOVE_L_AW_DN_MASK = 0xF1FF`
 * (not `0xF1F8` - the low 3 bits are now FIXED, distinguishing this
 * sub-form from absolute long/PC-relative/immediate, all of which
 * share the same mode-111 top bits), `AM_CPU_OPCODE_MOVE_L_AW_DN_MATCH
 * = 0x2038`. Verified TWO ways: (1) direct bit construction from the
 * field layout above; (2) decoding Musashi's own raw opcode-table row
 * `move 32 aw d` (`0010000111000...`, fetched directly), which per
 * R0027's own column-order finding names the WRITE direction
 * (dest=aw=absolute-word, source=d=Dn direct) - decoding it (with the
 * wildcarded source REGISTER field zeroed) gives `0x21C0`, confirming
 * this Release's own read-direction derivation's field positions are
 * correct (source mode=111 and its own register/sub-mode field=000
 * both fully fixed, only the OTHER operand's own register varies).
 *
 * Effective address = sign-extend(16-bit extension word) to 32 bits -
 * a real MC68000 hardware fact, not a project simplification: real
 * absolute short addressing reaches the bottom AND top 32KB of the
 * 24-bit physical address space via sign extension (an address with
 * the extension word's own top bit set becomes a HIGH, not a low,
 * 32-bit address once sign-extended - e.g. extension word 0x8000
 * becomes 0xFFFF8000, not 0x00008000). No `read_address_register`
 * call at all - the first addressing-mode handler with zero register
 * reads for its own address computation.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit extension word),
 * the same one-extension-word shape as Displacement's own `.L` form
 * (R0037), reapplied here with no register-addend term.
 *
 * A7 ALIASING: NOT APPLICABLE. This is the first addressing mode
 * where this is true by construction (no register operand at all),
 * not merely a "confirmed absent" finding the way Displacement's own
 * (R0037) and Indexed's own (R0041) A7-exception absence needed to be
 * checked and proven.
 *
 * Two sequential fallible Memory reads (extension word, then
 * effective address), reapplying R0037's own two-step-fallible-read
 * discipline unchanged.
 *
 * No adjacency hazard, and the project's FIRST FIVE-sibling non-
 * collision proof: source-mode-111/register-000 is distinct from
 * mode-010 (R0025), mode-011 (R0029), mode-100 (R0033), mode-101
 * (R0037), and mode-110 (R0041) - all five already-real sibling rows.
 *
 * CCR: identical shape to MOVE.L (An),Dn (R0025) - N/Z data-dependent
 * from the fetched value, V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5. ADR-0005
 * (CPU-Memory interaction) is unaffected - the same am_memory_read16/
 * read32 primitives. ADR-0007 (opcode dispatch table) is unaffected -
 * one more row with its own MASK/MATCH pair; ADR-0007 governs "one
 * handler per exact opcode pattern," not any specific MASK shape - a
 * mode whose own low 3 bits happen to be fixed rather than wildcarded
 * is still exactly one row, decoded exactly like every other row.
 * The absence of a register-based address term is instruction
 * semantics (this addressing mode has no register operand), not an
 * architectural boundary change - the 40th consecutive Release
 * reaching a "no new ADR" determination. See
 * releases/R0045_CPU_Move_Absolute_Short/specs/move_aw_dn_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_L_AW_DN_MATCH ((uint16_t)0x2038u)

/*
 * MOVE.L Dn,(xxx).W (Motorola MC68000 Family Programmer's Reference
 * Manual): the reverse direction of MOVE.L (xxx).W,Dn (R0045) -
 * completes the `.L`-size read/write pair for Absolute Short
 * addressing, mirroring R0025->R0026/R0029->R0030/R0033->R0034/
 * R0037->R0038/R0041->R0042's own exact "first vs mirror" pattern.
 *
 * *** ANOTHER NEW MASK SHAPE, distinct from BOTH prior shapes: unlike
 * every other write-direction row so far (`0xF1F8`, wildcarding a
 * 3-bit destination REGISTER field), Absolute Short as a DESTINATION
 * has no register field to wildcard at all - both its own "register"
 * bits (11-9) AND its own mode bits (8-6) are entirely FIXED (`000`
 * and `111` respectively), since there is no An/Dn number to vary,
 * only the SOURCE Dn register (bits 2-0) varies. This gives
 * `AM_CPU_OPCODE_MOVE_L_DN_AW_MASK = 0xFFF8` - the widest fixed mask
 * in the project so far, wildcarding only 3 bits total instead of the
 * usual 6. `AM_CPU_OPCODE_MOVE_L_DN_AW_MATCH = 0x21C0`. Verified TWO
 * ways: (1) direct bit construction (size=10, dest "register"
 * field=000 fixed, dest mode=111 fixed, source mode=000 [Dn direct]
 * fixed, source register=000 baseline/wildcarded) =
 * `0010 0000 1100 0000` wait -> `0010 0001 1100 0000` = `0x21C0`;
 * (2) this exact value was ALREADY independently decoded as a
 * byproduct of R0045's own Gate 0 research (Musashi's own explicitly-
 * named `move 32 aw d` row) - reused here per the "reuse findings, but
 * re-verify before trusting" discipline, re-confirmed against the bit
 * layout fresh rather than blindly copied.
 *
 * Effective address = sign-extend(16-bit extension word) to 32 bits -
 * identical computation to R0045's own read direction, reused
 * unchanged for the WRITE address this time. No `read_address_register`
 * call at all, on EITHER side of this instruction - the first write-
 * direction handler in the project with zero register reads for its
 * own address computation.
 *
 * PC advancement: pc += 4, identical to R0045.
 *
 * A7 ALIASING: NOT APPLICABLE, for the same by-construction reason
 * R0045 established - no register operand contributes to the address
 * at all.
 *
 * Two sequential fallible Memory operations, reapplied with the
 * SECOND one now a WRITE instead of a read (R0038's own established
 * shape): the extension-word read (at pc+2) and the effective-address
 * WRITE (am_memory_write32) are each independently fallible. On EITHER
 * failure, cpu AND memory are both left completely unmodified - pc is
 * NOT advanced even if the extension word was already read.
 *
 * No adjacency hazard, and the project's FIRST FIVE-sibling non-
 * collision proof on the WRITE side: destination-mode-111/register-000
 * is distinct from mode-010 (R0026), mode-011 (R0030), mode-100
 * (R0034), mode-101 (R0038), and mode-110 (R0042) - all five
 * already-real write-direction sibling rows.
 *
 * CCR: identical shape to MOVE.L Dn,(An) (R0026) - N/Z data-dependent
 * from the moved value, V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5, the same
 * argument R0045 already established for the new MASK-shape question
 * (a new numeric MASK value is a new instance of ADR-0007's own
 * existing parameter space, not a new dispatch mechanism) applies
 * identically here - the 41st consecutive Release reaching a "no new
 * ADR" determination. See
 * releases/R0046_CPU_Move_Absolute_Short_Write/specs/move_dn_aw_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_DN_AW_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_L_DN_AW_MATCH ((uint16_t)0x21C0u)

/*
 * MOVE.B (xxx).W,Dn / MOVE.W (xxx).W,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0045's own byte/word second wave
 * for the READ direction (mirrors R0025->R0027/R0037->R0039/
 * R0041->R0043's own analogous patterns). Same MASK shape as R0045
 * (`0xF1FF`, only the destination register wildcarded, the source's
 * own sub-mode field fixed at 000) - the SIZE field substitution
 * (top nibble only) is the ONLY thing that changes, reapplying the
 * established size-marker substitution kind exactly as every prior
 * byte/word second wave has. `AM_CPU_OPCODE_MOVE_B_AW_DN_MATCH =
 * 0x1038`, `AM_CPU_OPCODE_MOVE_W_AW_DN_MATCH = 0x3038` (from R0045's
 * own `0x2038`, changing only bits 13-12: 10=long -> 01=byte / 11=
 * word). Cross-checked against Musashi's own general "move 8/16 d ."
 * catch-all rows (the same unnamed-read-direction situation R0037/
 * R0045 both already found for their own `.L` reads - `x`/legend
 * confirms absolute-short as a legal source letter at both sizes).
 *
 * RE-CONFIRMED, NOT ASSUMED, per R0039's own standing discipline: does
 * this mechanism's own first byte-sized Release introduce new
 * machinery? Checked the actual facts for Absolute Short specifically
 * rather than pattern-matching R0039's/R0043's own conclusions (each
 * reached for a DIFFERENT mechanism): am_memory_read8 already exists
 * (R0027); Absolute Short has NO A7 exception at any width, on EITHER
 * direction, because it has no register operand at all (confirmed
 * R0045/R0046) - neither prior precedent's own underlying NEED is
 * present here either, so this Release introduces NOTHING new: a
 * three-way combination of R0045's own sign-extend-as-address
 * computation, already-existing am_memory_read8/read16, and R0009's
 * own two-sided partial-width write idiom, jointly exercised for the
 * first time on this mechanism but none individually new.
 *
 * PC advancement: pc += 4, identical to R0045 (one extension word,
 * regardless of the fetched value's own width).
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as R0045.
 *
 * Two sequential fallible Memory reads, reapplying R0037's/R0045's own
 * two-step-fallible-read discipline unchanged.
 *
 * No adjacency hazard, and the project's FIRST FIVE-sibling
 * non-collision proof against the byte/word-READ sibling set: source-
 * mode-111/register-000 is distinct from mode-010 (R0027), mode-011
 * (R0031), mode-100 (R0035), mode-101 (R0039), and mode-110 (R0043) -
 * a DIFFERENT sibling set than R0045's own `.L`-read five-sibling
 * proof, per the standing "sibling sets are per-size, not universal"
 * discipline (R0043's own lesson).
 *
 * CCR: identical shape to MOVE.B/W (An),Dn (R0027) - N/Z data-dependent
 * from the fetched (narrow, then sign-extended for N) value, V/C
 * unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 42nd
 * consecutive Release reaching this determination. See
 * releases/R0047_CPU_Move_Absolute_Short_Byte_Word/specs/move_aw_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_B_AW_DN_MATCH ((uint16_t)0x1038u)
#define AM_CPU_OPCODE_MOVE_W_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_W_AW_DN_MATCH ((uint16_t)0x3038u)

/*
 * MOVE.B Dn,(xxx).W / MOVE.W Dn,(xxx).W (Motorola MC68000 Family
 * Programmer's Reference Manual): R0046's own byte/word second wave
 * for the WRITE direction (mirrors R0026->R0028/R0038->R0040/
 * R0042->R0044's own analogous patterns). Closes the FULL read/write
 * x byte/word/long matrix for Absolute Short addressing - the SIXTH
 * mechanism to reach that state (after plain indirect, postincrement,
 * predecrement, displacement, indexed). Same MASK shape as R0046
 * (`0xFFF8`, both destination fields entirely fixed, only the source
 * register wildcarded) - the SIZE field substitution (top nibble
 * only) is the ONLY thing that changes, reapplying the established
 * size-marker substitution kind. `AM_CPU_OPCODE_MOVE_B_DN_AW_MATCH =
 * 0x11C0`, `AM_CPU_OPCODE_MOVE_W_DN_AW_MATCH = 0x31C0` (from R0046's
 * own `0x21C0`, changing only bits 13-12: 10=long -> 01=byte / 11=
 * word).
 *
 * RE-CONFIRMED, NOT ASSUMED, per the standing "reason the facts, don't
 * assume from a same-shaped precedent" discipline (R0039, reapplied
 * R0043, R0047): does this direction/width combination introduce new
 * machinery? Checked the actual facts rather than pattern-matching
 * R0040's/R0044's own conclusions (each reached for a DIFFERENT
 * mechanism): `am_memory_write8` already exists (R0028); Absolute
 * Short has NO A7 exception at any width, on EITHER direction, because
 * it has no register operand at all (confirmed R0045-R0047) - neither
 * prior precedent's own underlying NEED is present here either, so
 * this Release introduces NOTHING new: a three-way combination of
 * R0046's own sign-extend-as-write-address computation, already-
 * existing `am_memory_write8`/`write16`, and the narrow-value-
 * extraction half of R0009's own two-sided partial-width idiom,
 * jointly exercised for the first time on this mechanism's own write
 * side at narrow widths but none individually new.
 *
 * PC advancement: pc += 4, identical to R0045-R0047.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as R0045-
 * R0047.
 *
 * Two sequential fallible Memory operations, second now a WRITE:
 * reapplies R0038's/R0046's own established shape.
 *
 * No adjacency hazard, and the project's FIRST FIVE-sibling
 * non-collision proof against the byte/word-WRITE sibling set:
 * destination-mode-111/register-000 is distinct from mode-010
 * (R0028), mode-011 (R0032), mode-100 (R0036), mode-101 (R0040), and
 * mode-110 (R0044) - a DIFFERENT sibling set than R0046's own
 * `.L`-write set and R0047's own byte/word-READ set.
 *
 * CCR: identical shape to MOVE.B/W Dn,(An) (R0028) - N/Z data-
 * dependent from the moved (narrow, then sign-extended for N) value,
 * V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 43rd
 * consecutive Release reaching this determination. See
 * releases/R0048_CPU_Move_Absolute_Short_Write_Byte_Word/specs/move_dn_aw_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_DN_AW_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_B_DN_AW_MATCH ((uint16_t)0x11C0u)
#define AM_CPU_OPCODE_MOVE_W_DN_AW_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_W_DN_AW_MATCH ((uint16_t)0x31C0u)

/*
 * MOVE.L (xxx).L,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the project's SEVENTH addressing-mode mechanism - Absolute
 * Long, MC68000 mode 111 with register-field sub-selector 001 (fixed,
 * distinct from Absolute Short's own 000). Establishes the mechanism
 * first at `.L` size, read direction, mirroring every prior
 * mechanism's own "establish first" pattern (R0025/R0029/R0033/R0037/
 * R0041/R0045).
 *
 * Same MASK shape as R0045 (`0xF1FF`, destination register still
 * wildcarded, source's own full 6-bit field fixed) - only the MATCH's
 * own low 3 bits change from `000` to `001`.
 * `AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH = 0x2039`. Verified TWO ways: (1)
 * direct bit construction (size=10, dest register wildcard, dest
 * mode=000, source mode=111, source sub-mode=001) = `0x2039`; (2)
 * decoding Musashi's own raw opcode-table row `move 32 al d`
 * (`0010001111000...`, fetched directly), which per R0027's own
 * column-order finding names the WRITE direction (dest=al=absolute-
 * long, source=d=Dn direct) - decoding it (source register
 * wildcarded, zeroed) gives `0x23C0`, and its own field positions
 * (dest sub-mode field=001 fixed, dest mode=111 fixed, source
 * mode=000 fixed) directly confirm this Release's own read-direction
 * field-position derivation is correct - only the roles of source/
 * dest are swapped, exactly as R0045's own cross-check against
 * `move 32 aw d` established. The general read-direction catch-all
 * row (`move 32 d .`, legend `A+-DXWLdxI`) confirms Absolute Long
 * ('L') as a legal source class for this row shape, the same
 * unnamed-read-direction situation R0037/R0041/R0045 each already
 * found for their own mechanism's first read-direction Release.
 *
 * *** A GENUINELY NEW FACT, discovered during Gate 0 and worth
 * recording precisely: the 32-bit absolute address is read with a
 * SINGLE `am_memory_read32` call at `pc+2`, NOT two separate 16-bit
 * reads combined by hand. `am_memory_read32` already reads its own
 * four bytes MOST-SIGNIFICANT-BYTE-FIRST (see its own definition in
 * am_memory.c) - which is EXACTLY the real MC68000's own big-endian
 * instruction-stream convention for a 32-bit immediate/absolute
 * value spanning two consecutive extension words (high word at the
 * lower address). Because Memory is byte-addressable and the two
 * extension words are stored contiguously, one 32-bit big-endian read
 * already reconstructs the correct address - no separate word-order
 * assembly step is needed, and none is written. This means Absolute
 * Long's own handler has only TWO fallible Memory operations (the
 * address-word read, then the effective-address read), not three -
 * correcting an initial speculation in this Release's own Gate 0
 * planning notes that assumed two separate 16-bit reads would be
 * needed.
 *
 * NO SIGN-EXTENSION: unlike every Absolute Short handler (R0045-
 * R0048), the 32-bit value read directly IS the address - there is
 * nothing to sign-extend, since the value is already full-width.
 *
 * PC advancement: pc += 6 (opcode word + FOUR bytes forming the
 * 32-bit absolute address) - a NEW advancement amount, never used
 * before in this project (every prior addressing mode used only
 * pc += 2 or pc += 4).
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as
 * Absolute Short (R0045-R0048) - no register operand at all.
 *
 * No adjacency hazard, and the project's FIRST SIX-sibling non-
 * collision proof: source-mode-111/register-001 is distinct from
 * mode-010 (R0025), mode-011 (R0029), mode-100 (R0033), mode-101
 * (R0037), mode-110 (R0041), AND mode-111/register-000 (R0045,
 * Absolute Short - now a real implemented sibling, not just a
 * theoretical future one).
 *
 * CCR: identical shape to MOVE.L (An),Dn (R0025) - N/Z data-dependent
 * from the fetched value, V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5. ADR-0005 is
 * unaffected - the same am_memory_read32 primitive, already existing.
 * ADR-0007 is unaffected - one more row, decoded exactly like every
 * other row; the handler's own two-sequential-fallible-operation
 * shape is instruction-level data flow, not a new dispatch mechanism
 * (the same argument R0037/R0041 already established for their own
 * multi-step handlers). The 44th consecutive Release reaching a "no
 * new ADR" determination. See
 * releases/R0049_CPU_Move_Absolute_Long/specs/move_al_dn_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH ((uint16_t)0x2039u)

/*
 * MOVE.L Dn,(xxx).L (Motorola MC68000 Family Programmer's Reference
 * Manual): the reverse direction of MOVE.L (xxx).L,Dn (R0049) -
 * completes the `.L`-size read/write pair for Absolute Long
 * addressing, mirroring R0025->R0026/.../R0045->R0046's own exact
 * "first vs mirror" pattern.
 *
 * Same MASK shape as R0046 (`0xFFF8`, both destination fields entirely
 * fixed, only the source register wildcarded) - only the destination
 * sub-mode field changes from `000` (Absolute Short) to `001`
 * (Absolute Long). `AM_CPU_OPCODE_MOVE_L_DN_AL_MATCH = 0x23C0`.
 * Verified TWO ways: (1) direct bit construction (size=10, dest
 * "register"/sub-mode field=001 fixed, dest mode=111 fixed, source
 * mode=000 [Dn direct] fixed, source register=000 baseline/
 * wildcarded) = `0010 0011 1100 0000` = `0x23C0`; (2) this exact value
 * was ALREADY independently decoded as a byproduct of R0049's own
 * Gate 0 research (Musashi's own explicitly-named `move 32 al d` row)
 * - reused here per the "reuse findings, but re-verify before
 * trusting" discipline, re-confirmed against the bit layout fresh
 * rather than blindly copied.
 *
 * Effective address = the 32-bit value read directly via a single
 * `am_memory_read32` call at `pc+2` (R0049's own already-established
 * fact: that primitive's own big-endian byte order already matches
 * the real MC68000's own instruction-stream word order) - reused
 * unchanged for the WRITE address this time. No sign-extension, no
 * `read_address_register`/`write_address_register` call at all, on
 * EITHER side of this instruction.
 *
 * PC advancement: pc += 6, identical to R0049.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as R0049 -
 * no register operand contributes to the address at all.
 *
 * Two sequential fallible Memory operations, second now a WRITE
 * (R0038's/R0046's own established shape): the address-word read (at
 * `pc+2`, four bytes) and the effective-address WRITE
 * (`am_memory_write32`) are each independently fallible. On EITHER
 * failure, `cpu` AND `memory` are both left completely unmodified.
 *
 * No adjacency hazard, and the project's FIRST SIX-sibling non-
 * collision proof on the WRITE side: destination-mode-111/register-
 * 001 is distinct from mode-010 (R0026), mode-011 (R0030), mode-100
 * (R0034), mode-101 (R0038), mode-110 (R0042), AND mode-111/
 * register-000 (R0046, Absolute Short's own write row - now a real
 * implemented sibling).
 *
 * CCR: identical shape to MOVE.L Dn,(An) (R0026) - N/Z data-dependent
 * from the moved value, V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5, the same
 * argument R0049 already established applies identically here - the
 * 45th consecutive Release reaching a "no new ADR" determination. See
 * releases/R0050_CPU_Move_Absolute_Long_Write/specs/move_dn_al_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_DN_AL_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_L_DN_AL_MATCH ((uint16_t)0x23C0u)

/*
 * MOVE.B (xxx).L,Dn / MOVE.W (xxx).L,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0049's own byte/word second wave
 * for the READ direction (mirrors R0025->R0027/R0045->R0047's own
 * analogous patterns). Same MASK shape as R0049 (`0xF1FF`, only the
 * destination register wildcarded, the source's own sub-mode field
 * fixed at 001) - the SIZE field substitution (top nibble only) is
 * the ONLY thing that changes, reapplying the established size-marker
 * substitution kind. `AM_CPU_OPCODE_MOVE_B_AL_DN_MATCH = 0x1039`,
 * `AM_CPU_OPCODE_MOVE_W_AL_DN_MATCH = 0x3039` (from R0049's own
 * `0x2039`, changing only bits 13-12: 10=long -> 01=byte / 11=word).
 * Cross-checked against Musashi's own general "move 8/16 d ."
 * catch-all rows (legend confirms absolute-long 'L' as a legal source
 * letter at both sizes), and the explicitly-named WRITE-direction
 * rows `move 8 al d` (`0x13C0`) / `move 16 al d` (`0x33C0`), fetched
 * as a byproduct for the FUTURE write-direction byte/word Release
 * (R0052) - reuse per "reuse findings, but re-verify before trusting"
 * when that Release opens.
 *
 * RE-CONFIRMED, NOT ASSUMED, per the standing "reason the facts,
 * don't assume from a same-shaped precedent" discipline (R0039,
 * reapplied R0043/R0047): does Absolute Long's own first byte-sized
 * Release introduce new machinery? Checked the actual facts for
 * Absolute Long specifically rather than pattern-matching R0047's own
 * conclusion (reached for Absolute SHORT, a DIFFERENT mechanism):
 * am_memory_read8/read16 already exist (R0027); Absolute Long has NO
 * A7 exception at any width, on EITHER direction, because it has no
 * register operand at all (confirmed R0049/R0050) - neither prior
 * precedent's own underlying NEED is present here either, so this
 * Release introduces NOTHING new: a three-way combination of R0049's
 * own single-32-bit-address-read computation, already-existing
 * am_memory_read8/read16, and R0009's own two-sided partial-width
 * write idiom.
 *
 * PC advancement: pc += 6, identical to R0049/R0050 - the 32-bit
 * ADDRESS is always read in full regardless of the FETCHED VALUE's
 * own width.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as R0049.
 *
 * Two sequential fallible Memory reads (address word, then effective
 * address), reapplying R0049's own two-step-fallible-read discipline
 * unchanged.
 *
 * No adjacency hazard, and the project's FIRST SEVEN-sibling non-
 * collision proof: source-mode-111/register-001 is distinct from
 * mode-010 (R0027), mode-011 (R0031), mode-100 (R0035), mode-101
 * (R0039), mode-110 (R0043), AND mode-111/register-000 at BOTH byte
 * and word size (R0047, Absolute Short's own byte/word read rows -
 * now real implemented siblings) - one more sibling than R0049's own
 * six-sibling proof, since this Release must also avoid colliding
 * with Absolute Short's own byte/word rows in addition to the
 * original five.
 *
 * CCR: identical shape to MOVE.B/W (An),Dn (R0027) - N/Z data-
 * dependent from the fetched (narrow, then sign-extended for N)
 * value, V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 46th
 * consecutive Release reaching this determination. See
 * releases/R0051_CPU_Move_Absolute_Long_Byte_Word/specs/move_al_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_B_AL_DN_MATCH ((uint16_t)0x1039u)
#define AM_CPU_OPCODE_MOVE_W_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_W_AL_DN_MATCH ((uint16_t)0x3039u)

/*
 * MOVE.B Dn,(xxx).L / MOVE.W Dn,(xxx).L (Motorola MC68000 Family
 * Programmer's Reference Manual): R0050's own byte/word second wave
 * for the WRITE direction (mirrors R0026->R0028/R0046->R0048's own
 * analogous patterns). Closes the FULL read/write x byte/word/long
 * matrix for Absolute Long addressing - the SEVENTH mechanism to
 * reach that state (after plain indirect, postincrement,
 * predecrement, displacement, indexed, absolute short). Same MASK
 * shape as R0050 (`0xFFF8`, both destination fields entirely fixed,
 * only the source register wildcarded) - the SIZE field substitution
 * (top nibble only) is the ONLY thing that changes.
 * `AM_CPU_OPCODE_MOVE_B_DN_AL_MATCH = 0x13C0`,
 * `AM_CPU_OPCODE_MOVE_W_DN_AL_MATCH = 0x33C0` (from R0050's own
 * `0x23C0`, changing only bits 13-12: 10=long -> 01=byte / 11=word).
 * Both values were ALREADY independently decoded as a byproduct of
 * R0051's own Gate 0 research (Musashi's own explicitly-named
 * `move 8 al d` / `move 16 al d` rows) - reused here per the "reuse
 * findings, but re-verify before trusting" discipline, re-confirmed
 * against the bit layout fresh rather than blindly copied.
 *
 * RE-CONFIRMED, NOT ASSUMED, per the standing "reason the facts,
 * don't assume from a same-shaped precedent" discipline: does this
 * direction/width combination introduce new machinery? Checked the
 * actual facts rather than pattern-matching R0048's own conclusion
 * (reached for Absolute SHORT, a DIFFERENT mechanism):
 * `am_memory_write8`/`write16` already exist (R0028); Absolute Long
 * has NO A7 exception at any width, on EITHER direction, because it
 * has no register operand at all (confirmed R0049-R0051) - neither
 * prior precedent's own underlying NEED is present here either, so
 * this Release introduces NOTHING new: a three-way combination of
 * R0050's own single-32-bit-read write-address computation, already-
 * existing `am_memory_write8`/`write16`, and the narrow-value-
 * extraction half of R0009's own two-sided partial-width idiom.
 *
 * PC advancement: pc += 6, identical to R0049-R0051.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as
 * R0049-R0051.
 *
 * Two sequential fallible Memory operations, second now a WRITE:
 * reapplies R0038's/R0050's own established shape.
 *
 * No adjacency hazard, and the project's FIRST SEVEN-sibling non-
 * collision proof on the WRITE side: destination-mode-111/register-
 * 001 is distinct from mode-010 (R0028), mode-011 (R0032), mode-100
 * (R0036), mode-101 (R0040), mode-110 (R0044), AND mode-111/
 * register-000 at BOTH byte and word size (R0048, Absolute Short's
 * own byte/word write rows - now real implemented siblings).
 *
 * CCR: identical shape to MOVE.B/W Dn,(An) (R0028) - N/Z data-
 * dependent from the moved (narrow, then sign-extended for N) value,
 * V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 47th
 * consecutive Release reaching this determination. See
 * releases/R0052_CPU_Move_Absolute_Long_Write_Byte_Word/specs/move_dn_al_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_DN_AL_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_B_DN_AL_MATCH ((uint16_t)0x13C0u)
#define AM_CPU_OPCODE_MOVE_W_DN_AL_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_W_DN_AL_MATCH ((uint16_t)0x33C0u)

/*
 * MOVE.L (d16,PC),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the project's EIGHTH addressing-mode mechanism - Program
 * Counter Indirect with Displacement, MC68000 mode 111 with register-
 * field sub-selector 010. Establishes the mechanism first (and, per
 * real MC68000 hardware, ONLY - see below) at `.L` size, read
 * direction.
 *
 * Same MASK shape as R0045/R0049 (`0xF1FF`, destination register
 * wildcarded, source's own full 6-bit field fixed) - only the MATCH's
 * own low 3 bits change to `010`. `AM_CPU_OPCODE_MOVE_L_PCDI_DN_MATCH
 * = 0x203A`. Verified via direct bit construction (size=10, dest reg
 * wildcard, dest mode=000, source mode=111, source sub-mode=010) and
 * cross-checked against Musashi's own opcode-table legend (`m68k_in.c`,
 * fetched directly), which explicitly defines lowercase `d` as
 * "program counter indirect with displacement" and confirms it as a
 * legal source letter in the general `move 32 d .` read-direction
 * catch-all row - the same unnamed-read-direction situation every
 * prior mechanism's own first Release already found.
 *
 * *** THE KEY NEW FACT, verified against Musashi's own C decode logic
 * (`m68kcpu.h`'s `m68ki_get_ea_pcdi`) before writing any code, not
 * assumed: the base value for PC-relative addressing is the address
 * OF THE EXTENSION WORD ITSELF (`REG_PC` captured by Musashi's own
 * code BEFORE its own extension-word read advances it) - NOT the
 * address of the following instruction, and NOT the opcode word's own
 * address either. In this project's own convention, where `cpu->pc`
 * always holds the CURRENTLY EXECUTING opcode word's own address
 * throughout a handler's body, this means the PC-relative base is
 * `cpu->pc + 2` - the exact same address already used as the
 * extension-word READ LOCATION by every prior addressing mode's own
 * handler, now ALSO reused as the arithmetic BASE for this mechanism's
 * own effective address. This equivalence was verified explicitly via
 * Musashi's own source, not assumed merely because the numbers happen
 * to coincide.
 *
 * Effective address = (cpu->pc + 2) + sign-extend(16-bit displacement
 * read from that same address) - reapplying R0037's own extension-
 * word-read-then-sign-extend-then-add idiom unchanged, with `pc + 2`
 * substituted for `read_address_register(cpu, reg_an)`. No
 * `read_address_register` call at all - the base is the program
 * counter, not any entry in `cpu->d[]`/`cpu->a[]`.
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
 * CONSTRUCTION - a genuinely new structural fact for this project,
 * confirmed explicitly rather than silently assumed: the Motorola PRM
 * does not permit PC-relative addressing modes as a destination `<ea>`
 * for ANY instruction, and Musashi's own opcode table confirms this by
 * omission - no `move ... pcdi d` (or equivalently-shaped) destination
 * row exists anywhere in `m68k_in.c`; the only instruction referencing
 * `pcdi` at all is MOVEM, and only as ITS OWN source ("er" = effective
 * address to register). Every prior addressing-mode mechanism in this
 * project (R0025-R0052) established a read-direction "first" Release
 * that was later mirrored by a write-direction Release - this
 * mechanism explicitly BREAKS that pattern, permanently, not merely
 * "not yet implemented."
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word), identical to Displacement addressing's own `.L`
 * form (R0037).
 *
 * A7 ALIASING: NOT APPLICABLE, for a different reason than Absolute
 * Short/Long (R0045-R0052): there is no An/Dn register operand of any
 * kind - the base is the program counter itself.
 *
 * Two sequential fallible Memory reads (extension word, then
 * effective address), reapplying R0037's own two-step-fallible-read
 * discipline unchanged.
 *
 * No adjacency hazard, and the project's FIRST EIGHT-sibling non-
 * collision proof: source-mode-111/register-010 is distinct from
 * mode-010 (R0025), mode-011 (R0029), mode-100 (R0033), mode-101
 * (R0037), mode-110 (R0041), mode-111/register-000 (R0045, Absolute
 * Short), AND mode-111/register-001 (R0049, Absolute Long) - all
 * seven already-real sibling rows.
 *
 * CCR: identical shape to MOVE.L (An),Dn (R0025) - N/Z data-dependent
 * from the fetched value, V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5. ADR-0005 is
 * unaffected - the same am_memory_read16/read32 primitives. ADR-0007
 * is unaffected - one more row, decoded exactly like every other row;
 * using `cpu->pc` itself as an address-computation input (rather than
 * a `cpu->d[]`/`cpu->a[]` entry) is instruction semantics, not a new
 * CPU-Memory interaction shape - `cpu->pc` was already being read by
 * every prior handler for its own extension-word fetch, just never
 * before used as an ARITHMETIC BASE. The 48th consecutive Release
 * reaching a "no new ADR" determination. See
 * releases/R0053_CPU_Move_PC_Relative_Displacement/specs/move_pcdi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_L_PCDI_DN_MATCH ((uint16_t)0x203Au)

/*
 * MOVE.B (d16,PC),Dn / MOVE.W (d16,PC),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0053's own byte/word second wave
 * for the (only) read direction. Since PC-relative addressing has no
 * write direction at all (confirmed R0053), completing this Release
 * closes PC-relative Displacement's own ENTIRE addressing-mode
 * coverage - all three MOVE sizes, permanently read-only. Same MASK
 * shape as R0053 (`0xF1FF`, only the destination register wildcarded,
 * the source's own sub-mode field fixed at 010) - the SIZE field
 * substitution (top nibble only) is the ONLY thing that changes.
 * `AM_CPU_OPCODE_MOVE_B_PCDI_DN_MATCH = 0x103A`,
 * `AM_CPU_OPCODE_MOVE_W_PCDI_DN_MATCH = 0x303A` (from R0053's own
 * `0x203A`). Cross-checked against Musashi's own general "move 8/16
 * d ." catch-all rows (legend confirms lowercase `d`, PC-relative
 * displacement, as a legal source letter at both sizes) - the same
 * unnamed-read-direction situation every prior mechanism's own first
 * byte/word Release already found. Also re-confirmed (searching
 * `m68k_in.c` for every `pcdi` occurrence) that NO instruction
 * anywhere uses `pcdi` as a destination at any size - CHK2/CMP2,
 * CMPI, and TST all reference it only as their own source/operand,
 * reinforcing R0053's own finding rather than merely assuming it
 * transfers to these narrower sizes.
 *
 * RE-CONFIRMED, NOT ASSUMED, per the standing "reason the facts,
 * don't assume from a same-shaped precedent" discipline (R0039,
 * reapplied R0043/R0047/R0051): does this mechanism's own first
 * byte-sized Release introduce new machinery? Checked the actual
 * facts for PC-relative Displacement specifically rather than
 * pattern-matching R0047's/R0051's own conclusions (each reached for
 * a DIFFERENT mechanism): am_memory_read8/read16 already exist
 * (R0027); PC-relative addressing has NO A7 exception at any width,
 * because its own base is the program counter, not any register at
 * all (confirmed R0053) - neither prior precedent's own underlying
 * NEED is present here either, so this Release introduces NOTHING
 * new: a three-way combination of R0053's own `pc+2`-relative address
 * computation, already-existing am_memory_read8/read16, and R0009's
 * own two-sided partial-width write idiom.
 *
 * Sign-extension of the 16-bit displacement (already established at
 * `.L` size, R0053) is re-verified fresh at these narrower widths via
 * the established directed-failure idiom, not assumed to transfer
 * merely because the DISPLACEMENT's own width never changes - only
 * the FETCHED VALUE's own width does.
 *
 * PC advancement: pc += 4, identical to R0053 - the displacement is
 * always one 16-bit extension word regardless of the fetched value's
 * own width.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as R0053.
 *
 * Two sequential fallible Memory reads, reapplying R0053's own
 * two-step-fallible-read discipline unchanged.
 *
 * No adjacency hazard, and the project's FIRST EIGHT-sibling non-
 * collision proof against the byte/word-READ sibling set: source-
 * mode-111/register-010 is distinct from mode-010 (R0027), mode-011
 * (R0031), mode-100 (R0035), mode-101 (R0039), mode-110 (R0043),
 * mode-111/register-000 at BOTH byte and word size (R0047, Absolute
 * Short), AND mode-111/register-001 at BOTH byte and word size
 * (R0051, Absolute Long) - a DIFFERENT sibling set than R0053's own
 * `.L`-read eight-sibling proof.
 *
 * CCR: identical shape to MOVE.B/W (An),Dn (R0027) - N/Z data-
 * dependent from the fetched (narrow, then sign-extended for N)
 * value, V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 49th
 * consecutive Release reaching this determination. See
 * releases/R0054_CPU_Move_PC_Relative_Displacement_Byte_Word/specs/move_pcdi_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_B_PCDI_DN_MATCH ((uint16_t)0x103Au)
#define AM_CPU_OPCODE_MOVE_W_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_W_PCDI_DN_MATCH ((uint16_t)0x303Au)

/*
 * MOVE.L (d8,PC,Xn),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the project's NINTH addressing-mode mechanism - Program
 * Counter Indirect with Index (8-Bit Displacement), MC68000 mode 111
 * with register-field sub-selector 011. Establishes the mechanism
 * first (and, per real MC68000 hardware, ONLY - see below) at `.L`
 * size, read direction.
 *
 * Same MASK shape as R0053 (`0xF1FF`) - only the MATCH's own low 3
 * bits change to `011`. `AM_CPU_OPCODE_MOVE_L_PCIX_DN_MATCH = 0x203B`
 * (from R0053's own `0x203A`, changing only bits 2-0: 010 -> 011).
 * Verified via direct bit construction and cross-checked against
 * Musashi's own opcode-table legend (`m68k_in.c`, fetched directly),
 * which explicitly defines lowercase `x` as "program counter indirect
 * with index" and confirms it as a legal source letter in the general
 * `move 32 d .` read-direction catch-all row, in the SAME legend
 * string (`A+-DXWLdxI`) already used to confirm `d` (pcdi) at R0053 -
 * the same unnamed-read-direction situation every prior mechanism's
 * own first Release already found.
 *
 * *** THE BASE VALUE, verified fresh against Musashi's own C decode
 * logic (`m68kcpu.h`), not assumed to transfer from R0053's own
 * `pcdi` finding merely because both are "PC-relative": `pcix`'s own
 * effective-address function is `m68ki_get_ea_pcix(void)`, whose
 * entire body is `m68ki_use_program_space(); return
 * m68ki_get_ea_ix(REG_PC);` - it calls the SAME `m68ki_get_ea_ix`
 * function R0041's own `.L` Indexed handler is already grounded in,
 * passing `REG_PC` as the `An` parameter BY VALUE. Because C evaluates
 * that argument BEFORE `m68ki_get_ea_ix`'s own body runs its
 * extension-word read (`m68ki_read_imm_16()`, which is what actually
 * advances `REG_PC`), the captured `An` value is `REG_PC` AS IT STOOD
 * BEFORE the extension word was read - i.e. the extension word's own
 * address, byte-for-byte the same quantity R0053's own `m68ki_get_ea_pcdi`
 * captures as `old_pc` before ITS OWN extension-word read. So the base
 * is `cpu->pc + 2`, reused unchanged from R0053 - the two mechanisms'
 * own "base is captured before its own extension word is read" fact
 * is now independently confirmed twice, from two separate Musashi
 * functions, not merely assumed to hold for the second because it
 * held for the first.
 *
 * *** THE INDEX DECODE, confirmed identical to R0041's own Indexed
 * addressing (An-base) by direct inspection of `m68ki_get_ea_ix`'s own
 * body (the shared function both mechanisms call): under
 * `CPU_TYPE_IS_010_LESS` (the real-MC68000 branch, the same branch
 * R0041's own Gate 0 already cited), the brief extension word's own
 * sub-fields - index register type via bit15, index register number
 * via bits14-12 (`REG_DA[extension>>12]`), W/L size via bit11
 * (`BIT_B`), and a signed 8-bit displacement via bits7-0
 * (`MAKE_INT_8`) - are decoded IDENTICALLY regardless of what the base
 * itself is; the function's own signature takes the base as a plain
 * `uint An` parameter that never influences the extension word's own
 * bit-field layout. R0041's own decode logic (`index_is_an`,
 * `index_reg`, `index_is_long`, `disp8`) is therefore reused verbatim,
 * with no modification needed for the PC-relative base.
 *
 * Effective address = (cpu->pc + 2) + Xn(sign-extended per its own
 * W/L bit) + sign-extend(8-bit displacement) - R0041's own three-term
 * sum, reapplied unchanged, with `cpu->pc + 2` substituted for
 * `read_address_register(cpu, reg_an)` as the base (R0053's own
 * already-verified base value, reused not re-derived). No
 * `read_address_register` call for the BASE - the base is the program
 * counter - but `read_address_register`/`cpu->d[]` ARE still read for
 * the INDEX role, exactly as R0041's own handler already does; this is
 * the first mechanism in the project to combine "no register base"
 * with "a real register index" in one handler.
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
 * CONSTRUCTION - confirmed fresh, not assumed to transfer from R0053's
 * own `pcdi` finding: grepped Musashi's own `m68k_in.c` for every row
 * whose OWN DESTINATION spec-ea column (the second `spec ea` field) is
 * `pcix`, and for every MOVE row's own destination "allowed ea" legend
 * letter `x` - neither ever appears. Every MOVE destination row in the
 * table uses only `ai/pi/pd/di/ix/aw/al` as its own spec-ea, the exact
 * set of mechanisms this project has already given a write-direction
 * Release to (R0026/R0030/R0034/R0038/R0042/R0046/R0050) - `pcdi` and
 * `pcix` are both absent from that set, by construction, for the
 * identical Motorola-PRM reason R0053's own docs already state: no
 * PC-relative addressing mode is ever a legal destination `<ea>` on
 * real MC68000 hardware.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word), identical to R0041's own Indexed `.L` form and R0053's own
 * PC-relative Displacement `.L` form.
 *
 * A7 ALIASING: NOT APPLICABLE to the BASE (there is no base register
 * at all, same reason as R0053), but the INDEX register role - reused
 * from R0041 - CAN be A7, exactly as R0041's own dedicated A7-as-index
 * tests (in both privilege modes) already establish; this transfers
 * unchanged because the index decode itself is unchanged (see above),
 * confirmed by inspection rather than assumed merely because "it's
 * still PC-relative."
 *
 * Two sequential fallible Memory reads (extension word, then effective
 * address), reapplying R0041's/R0053's own two-step-fallible-read
 * discipline unchanged.
 *
 * No adjacency hazard, and the project's FIRST NINE-sibling non-
 * collision proof: source-mode-111/register-011 is distinct from
 * mode-010 (R0025), mode-011 (R0029), mode-100 (R0033), mode-101
 * (R0037), mode-110 (R0041), mode-111/register-000 (R0045, Absolute
 * Short), mode-111/register-001 (R0049, Absolute Long), AND
 * mode-111/register-010 (R0053, PC-relative Displacement) - all EIGHT
 * already-real sibling rows, one more than R0053's own eight-sibling
 * proof, since PC-relative Displacement's own `.L` row is now itself a
 * real sibling to avoid colliding with.
 *
 * CCR: identical shape to MOVE.L (d8,An,Xn),Dn (R0041) - N/Z data-
 * dependent from the fetched value, V/C unconditionally cleared, X
 * unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5. ADR-0005 is
 * unaffected - the same am_memory_read16/read32 primitives. ADR-0007
 * is unaffected - one more row, decoded exactly like every other row;
 * combining R0041's own index-decode machinery with R0053's own
 * program-counter-as-base machinery is a data-flow-level composition
 * of two ALREADY-PROVEN mechanisms, not a new subsystem relationship
 * or dispatch shape. The 50th consecutive Release reaching a "no new
 * ADR" determination. See
 * releases/R0055_CPU_Move_PC_Relative_Indexed/specs/move_pcix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_L_PCIX_DN_MATCH ((uint16_t)0x203Bu)

/*
 * MOVE.B (d8,PC,Xn),Dn / MOVE.W (d8,PC,Xn),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0055's own byte/word second wave
 * for the (only) read direction. Since PC-relative Indexed addressing
 * has no write direction at all (confirmed R0055, re-confirmed here at
 * these narrower sizes too), completing this Release closes PC-
 * relative Indexed's own ENTIRE addressing-mode coverage - all three
 * MOVE sizes, permanently read-only. Same MASK shape as R0055
 * (`0xF1FF`, only the destination register wildcarded, the source's
 * own sub-mode field fixed at 011) - the SIZE field substitution (top
 * nibble only) is the ONLY thing that changes.
 * `AM_CPU_OPCODE_MOVE_B_PCIX_DN_MATCH = 0x103B`,
 * `AM_CPU_OPCODE_MOVE_W_PCIX_DN_MATCH = 0x303B` (from R0055's own
 * `0x203B`). Cross-checked against Musashi's own general "move 8/16
 * d ." catch-all rows (legend confirms lowercase `x`, PC-relative
 * index, as a legal source letter at both sizes, in the same legend
 * string already used to confirm `d`/pcdi at R0054) - the same
 * unnamed-read-direction situation every prior mechanism's own first
 * byte/word Release already found. Also re-confirmed (grepping
 * `m68k_in.c` for every `pcix` occurrence, at every size) that no
 * instruction anywhere uses `pcix` as a destination: only MOVEM
 * references it, and only as its own source ("er" = effective address
 * to register) - reinforcing R0055's own finding rather than merely
 * assuming it transfers to these narrower sizes.
 *
 * RE-CONFIRMED, NOT ASSUMED, per the standing "reason the facts,
 * don't assume from a same-shaped precedent" discipline (R0039,
 * reapplied R0043/R0047/R0051/R0054): does this mechanism's own first
 * byte-sized Release introduce new machinery? Checked the actual
 * facts for PC-relative Indexed specifically rather than pattern-
 * matching R0054's own conclusion (reached for a DIFFERENT mechanism,
 * PC-relative Displacement, which has no index register at all):
 * am_memory_read8/read16 already exist (R0027); the brief-extension-
 * word decode and A7-as-index mixed case (R0055) are both entirely
 * size-independent - the extension word's own bit layout and the
 * index value's own sign-extension-per-W/L-bit logic never depend on
 * the FETCHED value's own width - neither prior precedent's own
 * underlying NEED is present here either, so this Release introduces
 * NOTHING new: a combination of R0055's own extension-word-decode/
 * three-term-sum computation, already-existing am_memory_read8/read16,
 * and R0009's own two-sided partial-width write idiom.
 *
 * PC advancement: pc += 4, identical to R0055 - the brief extension
 * word is always one 16-bit word regardless of the fetched value's
 * own width.
 *
 * A7 ALIASING: the same MIXED case as R0055 - NOT APPLICABLE to the
 * base (no base register at all), APPLICABLE to the index role
 * (reused from R0041), re-confirmed at these narrower sizes rather
 * than assumed to transfer merely because the SIZE changed.
 *
 * Two sequential fallible Memory reads, reapplying R0055's own
 * two-step-fallible-read discipline unchanged.
 *
 * No adjacency hazard, and the project's FIRST NINE-sibling non-
 * collision proof against the byte/word-READ sibling set: source-
 * mode-111/register-011 is distinct from mode-010 (R0027), mode-011
 * (R0031), mode-100 (R0035), mode-101 (R0039), mode-110 (R0043),
 * mode-111/register-000 at BOTH byte and word size (R0047, Absolute
 * Short), mode-111/register-001 at BOTH byte and word size (R0051,
 * Absolute Long), AND mode-111/register-010 at BOTH byte and word size
 * (R0054, PC-relative Displacement) - a DIFFERENT sibling set than
 * R0055's own `.L`-read nine-sibling proof.
 *
 * CCR: identical shape to MOVE.B/W (d8,An,Xn),Dn (R0043): N/Z data-
 * dependent from the fetched (narrow, then sign-extended for N) value,
 * V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 51st
 * consecutive Release reaching this determination. See
 * releases/R0056_CPU_Move_PC_Relative_Indexed_Byte_Word/specs/move_pcix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_B_PCIX_DN_MATCH ((uint16_t)0x103Bu)
#define AM_CPU_OPCODE_MOVE_W_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_W_PCIX_DN_MATCH ((uint16_t)0x303Bu)

/*
 * MOVE.L #imm,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the project's TENTH and FINAL MOVE addressing-mode
 * mechanism - Immediate, MC68000 mode 111 with register-field
 * sub-selector 100. Establishes the mechanism first (and, per real
 * MC68000 hardware, ONLY - see below) at `.L` size, read direction.
 *
 * Same MASK shape as R0045/R0049/R0053/R0055 (`0xF1FF`) - only the
 * MATCH's own low 3 bits change to `100`.
 * `AM_CPU_OPCODE_MOVE_L_IMM_DN_MATCH = 0x203C` (from R0055's own
 * `0x203B`, by the same one-per-step sequence 0x2038/0x2039/0x203A/
 * 0x203B/0x203C already confirmed at every prior mode-111
 * sub-selector). Verified via direct bit construction and cross-
 * checked against Musashi's own opcode-table legend (`m68k_in.c`,
 * fetched directly), which defines uppercase `I` as "immediate" in
 * the general `move 32 d .` read-direction catch-all row's own legend
 * string (`A+-DXWLdxI`) - the same unnamed-read-direction situation
 * every prior mechanism's own first Release already found. Unlike
 * every prior mode-111 sub-form, there is no dedicated named Musashi
 * row for immediate at all (no `move ... i d` row exists) - the
 * legend letter is the ONLY citation needed, since the general
 * catch-all row already covers it.
 *
 * *** THE KEY NEW FACT, verified against Musashi's own C decode logic
 * (`m68kcpu.h`) before writing any code: immediate operands are NOT
 * fetched via any `m68ki_get_ea_*` function at all (unlike every
 * other addressing mode in this project) - `OPER_I_32()` expands
 * directly to `m68ki_read_imm_32()`, which reads a 32-bit value
 * (two 16-bit words) directly. There is NO EFFECTIVE ADDRESS TO
 * COMPUTE - the extension word(s) themselves ARE the operand's own
 * value, not an address to dereference. This is the FIRST addressing-
 * mode handler in the project with only ONE fallible Memory operation
 * total (the value read itself), rather than the extension-word-read-
 * then-effective-address-read shape (or two-extension-word shape)
 * every prior mode-111 sub-form has required.
 *
 * Reuses `am_memory_read32`'s own already-verified big-endian byte
 * order (R0049's own finding) - a single call at `cpu->pc + 2` reads
 * the full 32-bit immediate value directly, no manual word-order
 * assembly needed, mirroring Absolute Long's own R0049 shape exactly
 * (though there the 32-bit value read was an ADDRESS to dereference;
 * here it directly IS the value).
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY CONSTRUCTION - for a
 * GENUINELY DIFFERENT REASON than either PC-relative mechanism
 * (R0053/R0055), confirmed explicitly rather than assumed to transfer:
 * an immediate value has no address at all to write back to - the
 * concept of "MOVE.L Dn,#imm" is not merely forbidden by hardware
 * convention (the way PC-relative destinations are), it is not even
 * semantically well-formed (there is nothing to be an lvalue).
 * Confirmed via Musashi's own opcode table: across every MOVE
 * destination row (`ai`/`pi`/`pd`/`di`/`ix`/`aw`/`al`, and the plain
 * `d`/`a` register-direct forms), the destination spec-ea column NEVER
 * contains `i` - immediate is exclusively a source-side concept.
 *
 * PC advancement: pc += 6 (opcode word + two 16-bit immediate
 * extension words), identical to Absolute Long's own R0049 advancement
 * amount, for an unrelated reason (there the two words formed an
 * address; here they form the value itself).
 *
 * A7 ALIASING: NOT APPLICABLE, for a genuinely THIRD distinct reason in
 * this project's history (after Absolute's "no register operand of any
 * kind" and PC-relative's "base is the program counter"): there is no
 * register operand of ANY role whatsoever, not even an index - the
 * extension words themselves ARE the value.
 *
 * ONE fallible Memory operation only (the 32-bit immediate read) - no
 * "effective address read failure" test category applies here, a
 * genuinely new test-suite shape distinct from every prior addressing
 * mode's own two-plus-fallible-operation shape.
 *
 * No adjacency hazard, and the project's FIRST NINE-sibling non-
 * collision proof: source-mode-111/register-100 is distinct from
 * mode-010 (R0025), mode-011 (R0029), mode-100 (R0033), mode-101
 * (R0037), mode-110 (R0041), mode-111/register-000 (R0045, Absolute
 * Short), mode-111/register-001 (R0049, Absolute Long),
 * mode-111/register-010 (R0053, PC-relative Displacement), AND
 * mode-111/register-011 (R0055, PC-relative Indexed) - all NINE
 * already-real sibling rows, the final and largest non-collision
 * proof MOVE's own addressing-mode surface will ever require.
 *
 * CCR: identical shape to MOVE.L (An),Dn (R0025): N/Z data-dependent
 * from the fetched value, V/C unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5, despite the
 * genuinely new single-fallible-operation handler shape. ADR-0005 is
 * unaffected - `am_memory_read32` is reused entirely unchanged; ADR-
 * 0005's own CPU-Memory interaction contract never mandated a minimum
 * operation count per handler. ADR-0007 is unaffected - one more row,
 * decoded exactly like every other row; a handler needing fewer
 * Memory operations than its siblings is instruction semantics (this
 * mechanism genuinely has no effective address), not a new dispatch
 * shape or CPU-Memory interaction pattern. The 52nd consecutive
 * Release reaching this determination. With this Release, MOVE's own
 * addressing-mode coverage is complete at `.L` size for ALL TEN
 * mechanisms - only the byte/word Immediate wave (R0058) remains
 * before MOVE's own addressing-mode surface is 100% closed. See
 * releases/R0057_CPU_Move_Immediate/specs/move_imm_dn_semantics.md.
 */
#define AM_CPU_OPCODE_MOVE_L_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_L_IMM_DN_MATCH ((uint16_t)0x203Cu)

/*
 * MOVE.B #imm,Dn / MOVE.W #imm,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0057's own byte/word second wave
 * for the (only) read direction. Since Immediate addressing has no
 * write direction at all (confirmed R0057), completing this Release
 * closes MOVE's own ENTIRE addressing-mode surface - all ten
 * mechanisms, at every size they support.
 *
 * Same MASK shape as R0057 (`0xF1FF`) - only the SIZE field
 * substitution (top nibble only) changes.
 * `AM_CPU_OPCODE_MOVE_B_IMM_DN_MATCH = 0x103C`,
 * `AM_CPU_OPCODE_MOVE_W_IMM_DN_MATCH = 0x303C` (from R0057's own
 * `0x203C`). Cross-checked against Musashi's own general "move 8/16
 * d ." catch-all rows (legend confirms uppercase `I`, immediate, as a
 * legal source letter at both sizes) - the same unnamed-read-
 * direction situation every prior mechanism's own first byte/word
 * Release already found.
 *
 * *** THE KEY FACT, re-verified fresh against Musashi's own
 * `m68ki_read_imm_8` (not merely assumed to carry over from R0057's
 * own byproduct citation, per "reuse findings, but re-verify before
 * trusting"): `m68ki_read_imm_8()` is defined as
 * `MASK_OUT_ABOVE_8(m68ki_read_imm_16())` - a byte-sized immediate is
 * read as a FULL 16-bit extension word, then masked to its own low
 * byte. This is a genuine departure from every other byte-sized MOVE
 * handler in this project (R0027/R0031/R0035/R0039/R0043/R0047/
 * R0051/R0054/R0056), all of which call `am_memory_read8` directly at
 * an EFFECTIVE ADDRESS - Immediate addressing has no effective
 * address at all, and real MC68000 hardware always fetches extension
 * words at full 16-bit width, never as a standalone byte. This
 * Release's own byte handler therefore calls `am_memory_read16` (not
 * `am_memory_read8`) and masks the result to its own low 8 bits -
 * confirmed as the ONE genuinely new mechanism-specific fact this
 * byte-sized wave introduces, breaking the "byte/word wave introduces
 * nothing new" pattern every recent mode-111 sub-form's own byte wave
 * has followed (R0047/R0051/R0054/R0056).
 *
 * The WORD form needs no such adjustment: `am_memory_read16` reads
 * the full 16-bit value directly, exactly as R0057's own `.L` form
 * reads its own 32-bit value directly - the extension word's own full
 * value already IS the operand.
 *
 * PC advancement: pc += 4 for BOTH sizes (opcode word + one 16-bit
 * immediate extension word) - re-confirmed fresh, not assumed from
 * R0057's own `.L`-size `pc += 6` (two extension words).
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as R0057 -
 * no register operand of any role whatsoever, re-confirmed at these
 * narrower sizes.
 *
 * ONE fallible Memory operation only, at each size - re-confirmed
 * fresh, not assumed: the "effective address read failure" test
 * category still does not apply, since there is still no effective
 * address at either size.
 *
 * No adjacency hazard, and the project's FINAL non-collision proof
 * for MOVE's own addressing-mode surface, against the byte/word-READ
 * sibling set: source-mode-111/register-100 is distinct from
 * mode-010 (R0027), mode-011 (R0031), mode-100 (R0035), mode-101
 * (R0039), mode-110 (R0043), mode-111/register-000 at BOTH byte and
 * word size (R0047, Absolute Short), mode-111/register-001 at BOTH
 * byte and word size (R0051, Absolute Long), mode-111/register-010 at
 * BOTH byte and word size (R0054, PC-relative Displacement), AND
 * mode-111/register-011 at BOTH byte and word size (R0056,
 * PC-relative Indexed) - all NINE already-real sibling rows, the last
 * non-collision proof MOVE's own addressing-mode surface will ever
 * require.
 *
 * CCR: identical shape to MOVE.B/W (An),Dn (R0027): N/Z data-dependent
 * from the fetched (narrow, then sign-extended for N) value, V/C
 * unconditionally cleared, X unaffected.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5, despite the
 * genuinely new byte-read-width fact - the 53rd consecutive Release
 * reaching this determination. Reading a 16-bit word and masking it
 * (rather than reading an 8-bit value directly) is instruction
 * semantics specific to how real MC68000 hardware fetches extension
 * words, not a new CPU-Memory interaction shape (ADR-0005, still just
 * `am_memory_read16`) or dispatch mechanism (ADR-0007, still one more
 * linearly-scanned row). WITH THIS RELEASE, MOVE'S OWN ADDRESSING-
 * MODE SURFACE IS 100% COMPLETE - all ten mechanisms, every size each
 * supports, for the first time in the milestone's history. See
 * releases/R0058_CPU_Move_Immediate_Byte_Word/specs/move_imm_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_MOVE_B_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_B_IMM_DN_MATCH ((uint16_t)0x103Cu)
#define AM_CPU_OPCODE_MOVE_W_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVE_W_IMM_DN_MATCH ((uint16_t)0x303Cu)

/*
 * ADD.L Dn,Dn (Motorola MC68000 Family Programmer's Reference Manual):
 * encoding 1101 DDD 010 000 SSS - DDD (bits 11-9) selects the
 * destination data register, opmode 010 (bits 8-6) selects "long size,
 * <ea> + Dn -> Dn", and the effective address field (bits 5-0) is
 * fixed at mode 000 (Dn direct), register SSS (bits 2-0) selecting the
 * source. Same tightest-wildcard mask shape as MOVE.L/B/W.
 *
 *   ADD.L Dn,Dn: 1101 DDD 010 000 SSS
 *
 * Verified: ADD.L D0,D1 = 0xD280 (0xD280 & 0xF1F8 == 0xD080).
 *
 * Unlike MOVE's destination-mode field, this opcode carries no
 * MOVEA-style adjacency hazard: opmode is a 3-bit field distinct from
 * the effective-address mode field, and opmode 010 unambiguously means
 * "long, <ea>+Dn->Dn" with DDD always a data register. ADDA.L (add to
 * an address register) lives at an entirely different opmode value
 * (111), not at any bit pattern this mask/match can match - there is
 * no reserved or different-mnemonic form hiding inside this specific
 * match the way MOVEA.L/MOVEA.W/the reserved MOVE.B-destination-001
 * pattern did (R0008/R0009). Confirmed by a dedicated regression test
 * in tests/machine/test_cpu_add.c rather than left as an unstated
 * assumption. See
 * releases/R0010_CPU_Add_Long/specs/add_semantics.md.
 *
 * This is the project's first instruction with real, data-dependent
 * V (signed overflow) and C (unsigned carry) computation - every
 * prior handler unconditionally cleared both. X is set identically to
 * C (see AM_CPU_SR_X above) - the first instruction to touch X at
 * all.
 */
#define AM_CPU_OPCODE_ADD_L_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_L_DN_DN_MATCH ((uint16_t)0xD080u)

/*
 * ADD.B Dn,Dn, ADD.W Dn,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): same ADD encoding family as ADD.L above - only
 * the opmode field (bits 8-6) differs: 000=byte, 001=word (010=long,
 * already used by ADD_L). Both fix the effective-address field at
 * mode 000 (Dn direct), identical mask shape to ADD.L's.
 *
 *   ADD.B Dn,Dn: 1101 DDD 000 000 SSS
 *   ADD.W Dn,Dn: 1101 DDD 001 000 SSS
 *
 * Verified: ADD.B D0,D1 = 0xD200 (0xD200 & 0xF1F8 == 0xD000).
 * ADD.W D0,D1 = 0xD240 (0xD240 & 0xF1F8 == 0xD040).
 *
 * No adjacency hazard: ADDA has no byte form at all (address
 * registers cannot hold bytes - same fact as MOVEA.B's non-existence,
 * R0009); its word form lives at opmode 011, not 000/001. See
 * add_semantics.md's opmode table (R0010).
 *
 * These exact opcodes (0xD000/0xD040, dst=src=D0) were R0010's own
 * "not yet implemented" misdecode-regression opcodes in
 * tests/machine/test_cpu_add.c - now real, legal ADD.B D0,D0 / ADD.W
 * D0,D0 encodings (self-doubling, like ADD.L D3,D3's existing case).
 * Those two tests are UPDATED (not deleted) this Release, the same
 * pattern tests/machine/test_cpu_swap.c used when EXT.W/EXT.L became
 * real in R0007: reframed from "is rejected" to "produces its own
 * real effect, not ADD.L's."
 *
 * Combines, for the first time in one handler, three previously
 * separate idioms: two-sided partial-width read/write (MOVE.B/W,
 * R0009), widen-for-flags-only for N/Z (EXT.W, R0007), and real V/C/X
 * computation (ADD.L, R0010) - but now computed AT THE NARROWER WIDTH
 * itself (byte/word arithmetic), not derived from a 32-bit
 * computation. No prior Release computed carry/overflow narrower than
 * 32 bits. See
 * releases/R0013_CPU_Add_Byte_Word/specs/add_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_B_DN_DN_MATCH ((uint16_t)0xD000u)
#define AM_CPU_OPCODE_ADD_W_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_W_DN_DN_MATCH ((uint16_t)0xD040u)

/*
 * ADD.L (An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the CPU Architecture milestone's FIRST non-MOVE
 * addressing-mode instruction - opens the milestone's next phase
 * (Manifest Sec 5.3 gaps registry, reasoned explicitly in
 * CPU_MILESTONE_STATE.md rather than defaulted). Reuses MOVE's own
 * ENTIRE plain Address Register Indirect address-computation
 * machinery (R0025's own `read_address_register` call and
 * `am_memory_read32` call, byte-for-byte unchanged) as the SOURCE
 * operand, then combines that fetched value with R0010's own already-
 * proven ADD.L Dn,Dn CCR formula (genuine V/C computation, X mirroring
 * C) unchanged - the destination register is BOTH the second operand
 * AND the result, exactly as the `Dn,Dn` form already established.
 *
 * Same MASK shape as ADD.L Dn,Dn (`0xF1F8`) - the effective-address
 * MODE field (bits 5-3) was ALREADY fixed by that form's own mask
 * (fixed at `000`, Dn direct); this Release only changes WHAT it is
 * fixed AT (`010`, Address Register Indirect), reusing the exact
 * "opmode fixed, ea-mode fixed, both register fields wildcarded" mask
 * SHAPE MOVE's own R0025 established for the identical reason.
 * `AM_CPU_OPCODE_ADD_L_AI_DN_MATCH = 0xD090` (from `0xD080`, changing
 * only bits 5-3: `000` -> `010`). Verified via direct bit construction
 * and cross-checked against Musashi's own opcode-table row
 * (`add 32 er .`, bit pattern `1101...010......`, allowed-ea legend
 * `A+-DXWLdxI` - the same unnamed general-catch-all-row situation
 * MOVE's own first Release of every mechanism already found; `A`
 * confirms Address Register Indirect as a legal source class for this
 * exact opmode).
 *
 * No adjacency hazard, re-confirmed at this new ea-mode value: ADDA.L
 * lives at an entirely different opmode (111, per R0010's own
 * already-established finding) - this Release changes only the
 * EA-MODE field, never the OPMODE field, so ADDA's own exclusion
 * (already proven for the `Dn,Dn` ea-mode-000 case) applies
 * identically here, since it was never contingent on the ea-mode
 * value in the first place.
 *
 * PC advancement: pc += 2 (opcode word only) - Address Register
 * Indirect has no extension word at all, identical to MOVE's own
 * R0025 finding.
 *
 * A7 ALIASING: reuses `read_address_register`'s own already-proven
 * usp/ssp resolution unchanged, at a genuinely new call site (an ADD
 * instruction's own source-address role) - confirming this helper's
 * own design is truly mnemonic-agnostic, not just addressing-mode-
 * agnostic as MOVE's own reuses across mechanisms already showed.
 *
 * One fallible Memory operation (the effective-address read) -
 * identical shape to MOVE.L (An),Dn's own R0025 finding.
 *
 * CCR: IDENTICAL formula to ADD.L Dn,Dn (R0010) - re-confirmed, not
 * assumed, that genuine V/C/X computation is unaffected by WHERE the
 * source operand came from (a register vs. a Memory-fetched value).
 * The arithmetic itself only ever sees two `uint32_t` values; it
 * cannot distinguish their own origin.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 54th
 * consecutive Release reaching this determination. ADR-0005 is
 * unaffected - the same `am_memory_read32` primitive, called exactly
 * as MOVE's own R0025 already calls it. ADR-0007 is unaffected - one
 * more row, decoded exactly like every other row. A NEW MNEMONIC
 * combined with an ALREADY-PROVEN addressing mechanism is a data-flow-
 * level composition (MOVE's own address computation + ADD's own CCR
 * formula), not a new subsystem relationship or dispatch shape - the
 * same reasoning every MOVE "mirror release" already established,
 * now confirmed to hold across a MNEMONIC boundary too, not just a
 * direction/size boundary. See
 * releases/R0059_CPU_Add_Address_Register_Indirect/specs/add_ai_dn_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_L_AI_DN_MATCH ((uint16_t)0xD090u)

/*
 * ADD.L Dn,(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0059's own write-direction mirror - but NOT a plain
 * overwrite the way every one of MOVE's own ten write-direction
 * mechanisms was. Verified via Musashi's own C decode logic
 * (`m68k_in.c`'s `M68KMAKE_OP(add, 32, re, .)`, fetched directly, not
 * just the opcode table's own row) before writing any code:
 *
 *   uint ea = M68KMAKE_GET_EA_AY_32;
 *   uint src = DX;
 *   uint dst = m68ki_read_32(ea);
 *   uint res = src + dst;
 *   ... flags computed from src, dst, res ...
 *   m68ki_write_32(ea, FLAG_Z);
 *
 * This is a genuine READ-MODIFY-WRITE: the destination Memory
 * location's own CURRENT value is read, added to Dn, and the SUM
 * written back to that same address - `<ea> = <ea> + Dn`. Dn itself
 * is NEVER modified - it is pure source here, the opposite role from
 * the `<ea>,Dn` direction (R0059) where Dn was both operand and
 * result. This is the FIRST read-modify-write pattern in this
 * project's own history - every prior write-direction handler, across
 * all of MOVE's own ten mechanisms, performed a pure write with no
 * preceding read of the destination.
 *
 * Same MASK shape (`0xF1F8`) as every ADD row so far - opmode `110`
 * (bits 8-6, the "re" / register-to-effective-address direction) and
 * ea-mode `010` (bits 5-3, Address Register Indirect) both fixed,
 * both register fields (DDD source, AAA destination-address) still
 * wildcarded. `AM_CPU_OPCODE_ADD_L_DN_AI_MATCH = 0xD190`. Verified via
 * direct bit construction and cross-checked against Musashi's own
 * opcode-table row (`add 32 re .`, bit pattern `1101...110......`,
 * allowed-ea legend `A+-DXWL...` - no lowercase `d`/`x`/`I`, confirming
 * PC-relative/immediate are NOT legal destinations, consistent with
 * every prior write-direction finding in this project).
 *
 * CCR: the IDENTICAL formula to ADD.L Dn,Dn (R0010) / ADD.L (An),Dn
 * (R0059) - re-confirmed via Musashi's own C source that `src`/`dst`/
 * `res` feed the SAME N/V/C/X/Z bit-trick computations regardless of
 * which operand is register-sourced and which is Memory-sourced; only
 * the INPUT ROLES differ (here, Dn is `src`, the Memory read is
 * `dst`), never the formula itself.
 *
 * TWO fallible Memory operations (the destination read, then the
 * destination write) at the SAME address - a genuinely new failure-
 * mode shape: unlike every prior two-fallible-operation MOVE handler
 * (which read TWO DIFFERENT addresses, e.g. extension word then
 * effective address), this handler's own two operations target the
 * IDENTICAL address. Both get their own dedicated failure test.
 *
 * PC advancement: pc += 2 (opcode word only), identical to every
 * plain-indirect ADD/MOVE handler so far.
 *
 * A7 aliasing: reuses `read_address_register` unchanged for the
 * destination address, identical role to R0059's own source-address
 * usage.
 *
 * No adjacency hazard: re-confirmed against ADDA (opmode 111, an
 * entirely different opmode value from this row's own `110`) and
 * against R0059's own `<ea>,Dn` row (opmode `010`, a different opmode
 * entirely) - the OPMODE field alone disambiguates every ADD-family
 * row, confirmed fresh at this THIRD opmode value now in use.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5, despite the
 * genuinely new read-modify-write handler SHAPE - the 55th consecutive
 * Release reaching this determination. ADR-0005 is unaffected - still
 * just `am_memory_read32`/`am_memory_write32`, called twice instead
 * of once each; ADR-0005's own contract never limited a handler to a
 * single call of either primitive. ADR-0007 is unaffected - one more
 * row, decoded exactly like every other row. Reading before writing
 * at the same address is instruction semantics (this is what real
 * MC68000 hardware's own `<ea> = <ea> + Dn` actually requires), not a
 * new CPU-Memory interaction shape or dispatch mechanism. See
 * releases/R0060_CPU_Add_Address_Register_Indirect_Write/specs/add_dn_ai_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_L_DN_AI_MATCH ((uint16_t)0xD190u)

/*
 * ADD.B (An),Dn / ADD.W (An),Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): R0059's own byte/word second wave for the read
 * direction, mirroring R0025->R0027's own analogous pattern. Same
 * MASK shape (`0xF1F8`) - only the opmode field's own top nibble
 * changes: `000`=byte, `001`=word (vs `010`=long, R0059).
 * `AM_CPU_OPCODE_ADD_B_AI_DN_MATCH = 0xD010`,
 * `AM_CPU_OPCODE_ADD_W_AI_DN_MATCH = 0xD050`. Verified via direct bit
 * construction and cross-checked against Musashi's own opcode-table
 * rows (`add 8 er .` / `add 16 er .`, bit patterns
 * `1101...000......` / `1101...001......`).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic
 * (`M68KMAKE_OP(add, 8, er, .)` / `add, 16, er, .`) that the fetched
 * value is read via a genuine narrow read (`m68ki_read_8`/`_16`
 * directly at the effective address) - NOT a wider read masked down
 * the way R0058's own Immediate byte form needed. This mirrors
 * R0027's own byte/word finding for MOVE exactly - no new mechanism.
 *
 * CCR: R0013's own ADD.B/W Dn,Dn formula (computed AT the narrower
 * width, not derived from a 32-bit computation) reused unchanged,
 * with the second operand now Memory-sourced instead of register-
 * sourced - re-confirmed via a full four-quadrant boundary matrix per
 * size, not assumed to transfer from R0059's own `.L`-size finding.
 *
 * PC advancement: pc += 2 (opcode word only), identical to R0059.
 *
 * One fallible Memory operation per size (the source read) -
 * identical shape to R0059's own `.L` finding.
 *
 * No adjacency hazard: ADDA has no byte form at all (R0010's own
 * finding); its word form lives at opmode `011`, distinct from this
 * Release's own `000`/`001`.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 56th
 * consecutive Release. See
 * releases/R0061_CPU_Add_Address_Register_Indirect_Byte_Word/specs/add_ai_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_B_AI_DN_MATCH ((uint16_t)0xD010u)
#define AM_CPU_OPCODE_ADD_W_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_W_AI_DN_MATCH ((uint16_t)0xD050u)

/*
 * ADD.B Dn,(An) / ADD.W Dn,(An) (Motorola MC68000 Family Programmer's
 * Reference Manual): R0060's own byte/word second wave for the write
 * (read-modify-write) direction, mirroring R0026->R0028's own
 * analogous pattern for MOVE. Closes ADD's own plain Address Register
 * Indirect matrix completely - all three sizes, both directions - the
 * FIRST ADD addressing-mode mechanism to reach that state.
 *
 * Same MASK shape (`0xF1F8`) - only the opmode field's own top nibble
 * changes: `100`=byte, `101`=word (vs `110`=long, R0060).
 * `AM_CPU_OPCODE_ADD_B_DN_AI_MATCH = 0xD110`,
 * `AM_CPU_OPCODE_ADD_W_DN_AI_MATCH = 0xD150`. Verified via direct bit
 * construction and cross-checked against Musashi's own opcode-table
 * rows (`add 8 re .` / `add 16 re .`, bit patterns
 * `1101...100......` / `1101...101......`, allowed-ea legend
 * `A+-DXWL...` - no lowercase `d`/`x`/`I`, confirming PC-relative/
 * immediate are NOT legal destinations at these sizes either).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic
 * (`M68KMAKE_OP(add, 8, re, .)` / `add, 16, re, .`) that BOTH forms
 * are genuine READ-MODIFY-WRITE at their own narrow width - a direct
 * `m68ki_read_8`/`write_8` (or `_16`) pair at the effective address,
 * NOT a wider 32-bit read/write masked down. This confirms R0060's
 * own `<ea> = <ea> + Dn` finding holds unchanged at narrower widths,
 * re-verified fresh rather than assumed to transfer merely because
 * the mechanism is the same.
 *
 * CCR: R0013's own byte/word ADD formula (computed AT the narrower
 * width) reused unchanged, with the Memory-read value now playing the
 * `dst` role (the opposite role from R0061's own `<ea>,Dn` direction)
 * - re-confirmed via a full four-quadrant boundary matrix per size,
 * mirroring R0060's own `.L`-size confirmation.
 *
 * TWO fallible Memory operations per size (destination read, then
 * destination write) at the SAME address - identical shape to R0060's
 * own finding, including the same "successful read implies successful
 * write" documented behavior in this project's own flat Memory model.
 *
 * PC advancement: pc += 2 (opcode word only), identical to every
 * plain-indirect ADD handler so far.
 *
 * No adjacency hazard: ADDA has no byte form at all (R0010's own
 * finding); its word form lives at opmode `011`, distinct from this
 * Release's own `100`/`101`.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 57th
 * consecutive Release. See
 * releases/R0062_CPU_Add_Address_Register_Indirect_Write_Byte_Word/specs/add_dn_ai_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_B_DN_AI_MATCH ((uint16_t)0xD110u)
#define AM_CPU_OPCODE_ADD_W_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_W_DN_AI_MATCH ((uint16_t)0xD150u)

/*
 * ADD.L (An)+,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the SECOND ADD addressing-mode mechanism - Postincrement,
 * mirroring MOVE's own R0029 establishment pattern. Reuses MOVE's own
 * `read_address_register`/`write_address_register` pair completely
 * unchanged: the value is read from the CURRENT address, THEN (only
 * on a successful read) the address register is incremented by 4 -
 * the identical ordering `handle_move_l_pi_dn` (R0029) already
 * established, now confirmed to hold across a mnemonic boundary too.
 *
 * Same MASK shape (`0xF1F8`) as every ADD row so far - only the
 * effective-address MODE field changes, from `010` (plain indirect,
 * R0059) to `011` (postincrement). `AM_CPU_OPCODE_ADD_L_PI_DN_MATCH =
 * 0xD098` (from `0xD090`, changing bits 5-3: `010` -> `011`, the
 * identical `+0x08` step MOVE's own R0029 already used deriving
 * `0x2018` from `0x2010`). Verified via direct bit construction and
 * cross-checked against Musashi's own opcode-table row (the general
 * `add 32 er .` catch-all, allowed-ea legend `A+-DXWLdxI` - the `+`
 * letter confirms postincrement as a legal source class, no dedicated
 * named row needed, the same unnamed-read-direction situation every
 * prior mechanism's own first Release already found).
 *
 * CCR: IDENTICAL formula to R0059's own plain-indirect finding -
 * re-confirmed, not assumed, that fetching from the PRE-increment
 * address changes nothing about how the fetched value composes with
 * ADD's own V/C/X computation.
 *
 * A7 byte-size exception: NOT YET RELEVANT at `.L` size (MOVE's own
 * R0031 finding only applies to a byte-sized postincrement wave) -
 * deferred explicitly to ADD's own eventual byte/word postincrement
 * Release, to be re-confirmed there rather than assumed.
 *
 * PC advancement: pc += 2 (opcode word only), identical to plain
 * indirect - postincrement has no extension word either.
 *
 * One fallible Memory operation (the source read) - if it fails, the
 * address register is NOT incremented, identical to MOVE's own R0029
 * finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/Dn,Dn rows (different ea-mode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 58th
 * consecutive Release. `write_address_register` (R0029) is reused
 * unchanged at a genuinely new (ADD's own) call site - confirming
 * this helper's own design is truly mnemonic-agnostic, the same
 * confirmation `read_address_register` already received at R0059.
 * See
 * releases/R0063_CPU_Add_Postincrement/specs/add_pi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_L_PI_DN_MATCH ((uint16_t)0xD098u)

/*
 * ADD.L Dn,(An)+ (Motorola MC68000 Family Programmer's Reference
 * Manual): R0063's own write-direction mirror - a read-modify-write
 * (like R0060's own plain-indirect finding) PLUS a postincrement side
 * effect. Same MASK shape (`0xF1F8`), opmode `110` (long, `Dn,<ea>`,
 * same as R0060) combined with ea-mode `011` (postincrement, same as
 * R0063). `AM_CPU_OPCODE_ADD_L_DN_PI_MATCH = 0xD198` (from R0060's
 * own `0xD190`, the identical `+0x08` ea-mode step R0063 already used
 * deriving `0xD098` from `0xD090`). Verified via direct bit
 * construction and cross-checked against Musashi's own opcode-table
 * row (the general `add 32 re .` catch-all, allowed-ea legend
 * `A+-DXWL...` - the `+` letter confirms postincrement as a legal
 * destination class too).
 *
 * *** ORDERING, per this project's own established CONVENTION (not
 * necessarily identical to Musashi's own internal C timing, where the
 * postincrement side effect is bound to effective-address computation
 * itself): the read-modify-write happens at the address register's
 * OWN CURRENT value - the SAME address for both the internal read and
 * the final write, exactly as R0060's own plain-indirect handler
 * already does - and the address register is incremented by 4 ONLY
 * AFTER the WRITE (the LAST of the two Memory operations) succeeds.
 * This extends the "cpu completely untouched on any failure"
 * invariant to the address register too, consistent with R0029's/
 * R0030's/R0063's own already-established convention, applied here
 * rather than re-derived.
 *
 * THREE distinct outcomes, each with its own dedicated test: (a) the
 * destination READ fails - cpu and address register both untouched;
 * (b) the destination WRITE fails (read already succeeded) - cpu
 * (including Dn, pure source) and address register both STILL
 * untouched; (c) success - Dn unchanged, Memory holds the sum, the
 * address register is incremented by 4.
 *
 * CCR: identical formula to R0060's own finding, unaffected by the
 * pending increment - re-confirmed via a four-quadrant matrix.
 *
 * PC advancement: pc += 2 (opcode word only) - postincrement has no
 * extension word either.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement-read/Dn,Dn rows
 * (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 59th
 * consecutive Release. `write_address_register` (R0029/R0063) is
 * reused unchanged, now combined with a read-modify-write for the
 * first time - a data-flow-level composition of two already-proven
 * mechanisms (R0060's own read-modify-write shape, R0063's own
 * postincrement-on-success ordering), not a new subsystem
 * relationship or dispatch shape. See
 * releases/R0064_CPU_Add_Postincrement_Write/specs/add_dn_pi_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_L_DN_PI_MATCH ((uint16_t)0xD198u)

/*
 * ADD.B (An)+,Dn / ADD.W (An)+,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0063's own byte/word second wave
 * for the READ direction, mirroring R0061's own analogous byte/word
 * wave for plain indirect and MOVE's own R0031 establishment pattern
 * for the A7 exception.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0063), ea-mode stays `011`
 * (postincrement). `AM_CPU_OPCODE_ADD_B_PI_DN_MATCH = 0xD018` (from
 * R0061's own `0xD010`, the identical `+0x08` ea-mode step R0063
 * already used deriving `0xD098` from `0xD090`).
 * `AM_CPU_OPCODE_ADD_W_PI_DN_MATCH = 0xD058` (from R0061's own
 * `0xD050`, same `+0x08` step). Verified via direct bit construction
 * and cross-checked against Musashi's own opcode-table row (the
 * general `add 8/16 er .` catch-all rows, allowed-ea legend
 * `A+-DXWLdxI` - the `+` letter confirms postincrement as a legal
 * source class at these sizes too).
 *
 * *** THE A7 BYTE-SIZE POSTINCREMENT EXCEPTION, RE-CONFIRMED FOR ADD
 * FOR THE FIRST TIME ***: MOVE's own R0031 established that a byte-
 * sized postincrement of A7 specifically advances by 2, not 1 (real
 * MC68000 hardware keeps the stack pointer word-aligned). This was
 * explicitly deferred (not assumed) at R0063's own `.L`-size Gate 0.
 * Re-derived fresh here: the SAME exception applies to ADD.B (An)+,Dn,
 * for the SAME hardware reason (An is aliased to the SAME physical A7
 * whether the opcode is MOVE or ADD) - reuses `postincrement_byte_amount`
 * (R0031, file-local to am_cpu.c) completely unchanged, the same
 * reusability already established for `read_address_register`/
 * `write_address_register` across the MOVE-to-ADD mnemonic boundary.
 * WORD size needs no equivalent handling - the increment (2) is
 * already even for every register, identical to `handle_move_w_pi_dn`'s
 * own reasoning.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down - mirroring R0061's
 * own byte/word finding for plain indirect exactly.
 *
 * CCR: R0013's own ADD.B/W formula reused unchanged, re-confirmed via
 * a four-quadrant boundary matrix per size, with the second operand
 * Memory-sourced from the pre-increment address.
 *
 * PC advancement: pc += 2 (opcode word only) - postincrement has no
 * extension word at any size.
 *
 * One fallible Memory operation per size (the source read); on
 * failure, the address register is NOT incremented - identical shape
 * to R0063's own `.L`-size finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect-byte/word/postincrement-long/Dn,Dn rows
 * (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 60th
 * consecutive Release. See
 * releases/R0065_CPU_Add_Postincrement_Byte_Word/specs/add_pi_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_B_PI_DN_MATCH ((uint16_t)0xD018u)
#define AM_CPU_OPCODE_ADD_W_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_W_PI_DN_MATCH ((uint16_t)0xD058u)

/*
 * ADD.B Dn,(An)+ / ADD.W Dn,(An)+ (Motorola MC68000 Family
 * Programmer's Reference Manual): R0064's own byte/word second wave
 * for the WRITE (read-modify-write-plus-postincrement) direction,
 * mirroring R0062's own analogous byte/word wave for plain indirect
 * write and MOVE's own R0031/R0032 establishment pattern for the A7
 * exception on the postincrement side effect.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0064), ea-mode stays `011`
 * (postincrement). `AM_CPU_OPCODE_ADD_B_DN_PI_MATCH = 0xD118` (from
 * R0062's own `0xD110`, the identical `+0x08` ea-mode step R0064
 * already used deriving `0xD198` from `0xD190`).
 * `AM_CPU_OPCODE_ADD_W_DN_PI_MATCH = 0xD158` (from R0062's own
 * `0xD150`, same `+0x08` step). Verified via direct bit construction
 * and cross-checked against Musashi's own opcode-table row (the
 * general `add 8/16 re .` catch-all rows, allowed-ea legend
 * `A+-DXWL...` - the `+` letter confirms postincrement as a legal
 * destination class too).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that
 * both forms are genuine READ-MODIFY-WRITE at their own narrow width -
 * a direct `m68ki_read_8`/`write_8` (or `_16`) pair at the effective
 * address, NOT a wider 32-bit read/write masked down - mirroring
 * R0062's own byte/word finding for plain indirect write exactly.
 *
 * *** ORDERING, per this project's own established CONVENTION,
 * unchanged from R0064's own `.L`-size finding: the read-modify-write
 * happens at the address register's OWN CURRENT value - the SAME
 * address for both the internal read and the final write - and the
 * address register is incremented ONLY AFTER the WRITE (the LAST of
 * the two Memory operations) succeeds.
 *
 * *** THE A7 BYTE-SIZE POSTINCREMENT EXCEPTION, RE-CONFIRMED FOR THE
 * WRITE DIRECTION ***: `ADD.B Dn,(An)+` with An=A7 advances A7 by 2,
 * not 1, the SAME hardware reason and the SAME `postincrement_byte_amount`
 * helper (R0031) reused unchanged - now confirmed relevant to a
 * read-modify-write handler for the first time (R0063's byte/word
 * sibling above is a pure read). WORD size needs no equivalent
 * handling, identical reasoning to `handle_move_w_dn_pi`.
 *
 * THREE distinct outcomes per size, each with its own dedicated test,
 * mirroring R0064's own `.L`-size set: (a) the destination READ fails
 * - cpu and address register both untouched; (b) the destination
 * WRITE fails (read already succeeded) - cpu (including Dn, pure
 * source) and address register both STILL untouched; (c) success - Dn
 * unchanged, Memory holds the sum, the address register is
 * incremented by the correct (A7-aware) amount.
 *
 * CCR: R0013's own byte/word ADD formula reused unchanged, re-confirmed
 * via a four-quadrant boundary matrix per size, unaffected by the
 * pending increment.
 *
 * PC advancement: pc += 2 (opcode word only) - postincrement has no
 * extension word at any size.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect-byte/word-write/postincrement-long-
 * write/Dn,Dn rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 61st
 * consecutive Release. WITH THIS PAIR, ADD's own Postincrement
 * mechanism is 100% COMPLETE at all three sizes, both directions - the
 * SECOND ADD addressing-mode mechanism (after plain Address Register
 * Indirect) to reach that state. See
 * releases/R0065_CPU_Add_Postincrement_Byte_Word/specs/add_dn_pi_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_B_DN_PI_MATCH ((uint16_t)0xD118u)
#define AM_CPU_OPCODE_ADD_W_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_W_DN_PI_MATCH ((uint16_t)0xD158u)

/*
 * ADD.L -(An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the THIRD ADD addressing-mode mechanism - Predecrement,
 * mirroring MOVE's own R0033 establishment pattern (as R0059 did for
 * plain indirect and R0063 did for postincrement). Deliberately scoped
 * to `.L` only, read direction only, mirroring R0059's/R0063's own
 * "long first, new mechanism in isolation" pattern.
 *
 * Same MASK shape (`0xF1F8`) as every ADD row so far - only the
 * effective-address MODE field changes, from `010` (plain indirect,
 * R0059) to `100` (predecrement). `AM_CPU_OPCODE_ADD_L_PD_DN_MATCH =
 * 0xD0A0` (from `0xD090`, changing bits 5-3: `010` -> `100`, a `+0x10`
 * step - the ea-mode field's own raw contribution is `mode_value * 8`,
 * so moving from mode 2 to mode 4 adds `2*8 = 0x10`, distinct from
 * postincrement's own `+0x08` step which moved from mode 2 to mode 3).
 * Verified via direct bit construction and cross-checked against
 * Musashi's own opcode-table row (the general `add 32 er .` catch-all,
 * allowed-ea legend `A+-DXWLdxI` - the `-` letter confirms
 * predecrement as a legal source class, no dedicated named row
 * needed, the same unnamed-read-direction situation every prior
 * mechanism's own first Release already found).
 *
 * *** DECREMENT-BEFORE-ACCESS: THE DEFINING FACT OF PREDECREMENT, THE
 * MIRROR IMAGE OF POSTINCREMENT'S OWN ACCESS-BEFORE-INCREMENT (R0063).
 * Real MC68000 semantics compute the effective address by subtracting
 * the operand's own size from An FIRST, then use that NEW (already-
 * decremented) value as the address for the actual Memory access - the
 * opposite order from postincrement, which always reads at An's own
 * CURRENT value and only updates An afterward. Reused UNCHANGED from
 * MOVE's own R0033 finding, re-confirmed fresh (not assumed) via a
 * dedicated test using DISTINCT poison values at the ORIGINAL and NEW
 * (decremented) addresses, the same discipline R0063's own
 * read-before-incrementing test already established for the opposite
 * mechanism.
 *
 * FAILURE INVARIANT, VERIFIED BY DIRECT INSPECTION OF MOVE's OWN
 * `handle_move_l_pd_dn` (not assumed from the general pattern - an
 * earlier, unverified assumption about this was caught and corrected
 * during this Release's own Gate 0, see CPU_MILESTONE_STATE.md's own
 * commit history): the new (decremented) address is computed into a
 * LOCAL variable first, but `write_address_register` is only called
 * AFTER the Memory read succeeds - so on a FAILED read, the address
 * register is NOT decremented, the SAME "cpu completely untouched on
 * any failure" invariant postincrement already follows, not a
 * different one.
 *
 * `read_address_register`/`write_address_register` (R0025/R0029,
 * already confirmed reusable across the MOVE-to-ADD mnemonic boundary
 * at R0059/R0063) are both reused unchanged again: `read_address_
 * register` resolves An's own CURRENT value first; the new
 * (decremented) address is computed into a local `uint32_t`; only on
 * a successful read is `write_address_register` called with that new
 * value.
 *
 * CCR: IDENTICAL formula to R0059's own plain-indirect finding -
 * re-confirmed, not assumed, that fetching from the decremented
 * address changes nothing about how the fetched value composes with
 * ADD's own V/C/X computation.
 *
 * A7 byte-size PREdecrement exception: NOT YET RELEVANT at `.L` size
 * (MOVE's own R0035 finding only applies to a byte-sized predecrement
 * wave) - deferred explicitly to ADD's own eventual byte/word
 * predecrement Release, to be re-confirmed there rather than assumed
 * (mirroring R0063's own analogous deferral for postincrement's own
 * A7 exception, which R0065 later confirmed transfers to ADD).
 *
 * PC advancement: pc += 2 (opcode word only), identical to plain
 * indirect and postincrement - predecrement has no extension word
 * either.
 *
 * One fallible Memory operation (the source read) - if it fails, the
 * address register is NOT decremented, identical in shape to MOVE's
 * own R0033 finding and to postincrement's own "only on success" rule.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/Dn,Dn rows (different
 * ea-mode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 62nd
 * consecutive Release. `read_address_register`/`write_address_register`
 * (R0025/R0029) are reused unchanged at a genuinely new (ADD's own,
 * predecrement) call site - confirming these helpers' own design
 * generalizes across addressing modes too, not just across the
 * MOVE-to-ADD mnemonic boundary. See
 * releases/R0066_CPU_Add_Predecrement/specs/add_pd_dn_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_L_PD_DN_MATCH ((uint16_t)0xD0A0u)

/*
 * ADD.L Dn,-(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0066's own write-direction mirror - a read-modify-write
 * (like R0060's own plain-indirect finding and R0064's own
 * postincrement-write finding) PLUS a decrement-before-access side
 * effect. Same MASK shape (`0xF1F8`), opmode `110` (long, `Dn,<ea>`,
 * same as R0060/R0064) combined with ea-mode `100` (predecrement,
 * same as R0066). `AM_CPU_OPCODE_ADD_L_DN_PD_MATCH = 0xD1A0` (from
 * R0060's own `0xD190`, the identical `+0x10` ea-mode step R0066
 * already used deriving `0xD0A0` from `0xD090`). Verified via direct
 * bit construction and cross-checked against the cached Musashi
 * opcode-table row (the general `add 32 re .` catch-all, allowed-ea
 * legend `A+-DXWL...` - the `-` letter confirms predecrement as a
 * legal destination class too).
 *
 * *** ORDERING: the new (decremented) address is computed FIRST -
 * subtracting 4 from An's own current value - and BOTH the internal
 * read and the final write happen AT that new address, mirroring
 * R0064's own postincrement-write shape but with the auto-modify
 * arithmetic computed before the access rather than after. The
 * decremented address is held in a LOCAL variable and only committed
 * via `write_address_register` AFTER the WRITE (the LAST of the two
 * Memory operations) succeeds - the SAME "cpu completely untouched on
 * any failure" invariant every prior auto-modify write handler
 * follows (R0030/R0032/R0034/R0064), re-confirmed rather than assumed
 * for this direction/mechanism combination specifically.
 *
 * THREE distinct outcomes, each with its own dedicated test, mirroring
 * R0064's own set: (a) the destination READ (at the new address)
 * fails - cpu and address register both untouched; (b) in this
 * project's own flat Memory model, a genuinely separate "read
 * succeeds, write fails" scenario does not exist (read and write
 * share one bounds check at one address) - documented explicitly via
 * a dedicated test that confirms the success path instead, mirroring
 * R0060's/R0064's own equivalent finding; (c) success - Dn unchanged
 * (pure source), Memory holds the sum at the new address, the address
 * register is decremented by 4.
 *
 * CCR: identical formula to R0060's own finding, unaffected by the
 * decrement - re-confirmed via a four-quadrant matrix.
 *
 * PC advancement: pc += 2 (opcode word only) - predecrement has no
 * extension word either.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement-read/Dn,Dn
 * rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 63rd
 * consecutive Release. `write_address_register` (R0029/R0066) is
 * reused unchanged, now combined with a read-modify-write AND a
 * decrement-before-access ordering for the first time - a data-flow-
 * level composition of two already-proven mechanisms (R0060's own
 * read-modify-write shape, R0066's own decrement-before-access
 * ordering), not a new subsystem relationship or dispatch shape. See
 * releases/R0067_CPU_Add_Predecrement_Write/specs/add_dn_pd_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_L_DN_PD_MATCH ((uint16_t)0xD1A0u)

/*
 * ADD.B -(An),Dn / ADD.W -(An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0066's own byte/word second wave
 * for the READ direction, mirroring R0065's own analogous byte/word
 * wave for postincrement and MOVE's own R0035 establishment pattern
 * for the A7 PREdecrement exception.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0066), ea-mode stays `100`
 * (predecrement). `AM_CPU_OPCODE_ADD_B_PD_DN_MATCH = 0xD020` (from
 * R0061's own `0xD010`, the identical `+0x10` ea-mode step R0066
 * already used deriving `0xD0A0` from `0xD090`).
 * `AM_CPU_OPCODE_ADD_W_PD_DN_MATCH = 0xD060` (from R0061's own
 * `0xD050`, same `+0x10` step). Verified via direct bit construction
 * and cross-checked against the cached Musashi opcode-table source
 * (the general `add 8/16 er .` catch-all rows, allowed-ea legend
 * `A+-DXWLdxI` - the `-` letter confirms predecrement as a legal
 * source class at these sizes too).
 *
 * *** THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, RE-CONFIRMED FOR ADD
 * FOR THE FIRST TIME ***: MOVE's own R0035 established that a byte-
 * sized predecrement of A7 specifically decrements by 2, not 1 (real
 * MC68000 hardware keeps the stack pointer word-aligned) - the mirror
 * of R0031's own postincrement finding, already confirmed to transfer
 * to ADD at R0065. Re-derived fresh here: the SAME exception applies
 * to `ADD.B -(An),Dn`, for the SAME hardware reason (An is aliased to
 * the SAME physical A7 whether the opcode is MOVE or ADD) - reuses
 * `predecrement_byte_amount` (R0035, file-local to `am_cpu.c`)
 * completely unchanged. WORD size needs no equivalent handling - the
 * decrement (2) is already even for every register, identical to
 * `handle_move_w_pd_dn`'s own reasoning.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down - mirroring R0061's
 * own byte/word finding for plain indirect exactly.
 *
 * CCR: R0013's own ADD.B/W formula reused unchanged, re-confirmed via
 * a four-quadrant boundary matrix per size, with the second operand
 * Memory-sourced from the new (decremented) address.
 *
 * PC advancement: pc += 2 (opcode word only) - predecrement has no
 * extension word at any size.
 *
 * One fallible Memory operation per size (the source read); on
 * failure, the address register is NOT decremented - identical shape
 * to R0066's own `.L`-size finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect-byte/word/postincrement-byte/word/
 * predecrement-long/Dn,Dn rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 64th
 * consecutive Release. See
 * releases/R0068_CPU_Add_Predecrement_Byte_Word/specs/add_pd_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_B_PD_DN_MATCH ((uint16_t)0xD020u)
#define AM_CPU_OPCODE_ADD_W_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_W_PD_DN_MATCH ((uint16_t)0xD060u)

/*
 * ADD.B Dn,-(An) / ADD.W Dn,-(An) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0067's own byte/word second wave
 * for the WRITE (read-modify-write-plus-decrement) direction,
 * mirroring R0065's own analogous byte/word wave for postincrement
 * write and MOVE's own R0035/R0036 establishment pattern for the A7
 * exception on the predecrement side effect.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0067), ea-mode stays `100`
 * (predecrement). `AM_CPU_OPCODE_ADD_B_DN_PD_MATCH = 0xD120` (from
 * R0062's own `0xD110`, the identical `+0x10` ea-mode step R0067
 * already used deriving `0xD1A0` from `0xD190`).
 * `AM_CPU_OPCODE_ADD_W_DN_PD_MATCH = 0xD160` (from R0062's own
 * `0xD150`, same `+0x10` step). Verified via direct bit construction
 * and cross-checked against the cached Musashi opcode-table source
 * (the general `add 8/16 re .` catch-all rows, allowed-ea legend
 * `A+-DXWL...` - the `-` letter confirms predecrement as a legal
 * destination class too).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that
 * both forms are genuine READ-MODIFY-WRITE at their own narrow width -
 * a direct `m68ki_read_8`/`write_8` (or `_16`) pair at the new
 * (decremented) address, NOT a wider 32-bit read/write masked down -
 * mirroring R0062's own byte/word finding for plain indirect write
 * exactly.
 *
 * *** ORDERING, unchanged from R0067's own `.L`-size finding: the new
 * (decremented) address is computed FIRST, and the read-modify-write
 * happens at that SAME new address - the address register is
 * committed ONLY AFTER the WRITE (the LAST of the two Memory
 * operations) succeeds.
 *
 * *** THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, RE-CONFIRMED FOR THE
 * WRITE DIRECTION ***: `ADD.B Dn,-(A7)` decrements A7 by 2, not 1,
 * the SAME hardware reason and the SAME `predecrement_byte_amount`
 * helper (R0035) reused unchanged - now confirmed relevant to a
 * read-modify-write handler for the first time (R0068's own byte/word
 * read-direction sibling above is a pure read). WORD size needs no
 * equivalent handling, identical reasoning to `handle_move_w_dn_pd`.
 *
 * THREE distinct outcomes per size, each with its own dedicated test,
 * mirroring R0067's own `.L`-size set.
 *
 * CCR: R0013's own byte/word ADD formula reused unchanged, re-confirmed
 * via a four-quadrant boundary matrix per size, unaffected by the
 * pending decrement.
 *
 * PC advancement: pc += 2 (opcode word only) - predecrement has no
 * extension word at any size.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect-byte/word-write/postincrement-byte/
 * word-write/predecrement-long-write/Dn,Dn rows (different ea-mode or
 * opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 65th
 * consecutive Release. WITH THIS PAIR, ADD's own Predecrement
 * mechanism is 100% COMPLETE at all three sizes, both directions - the
 * THIRD ADD addressing-mode mechanism (after plain Address Register
 * Indirect and Postincrement) to reach that state. See
 * releases/R0068_CPU_Add_Predecrement_Byte_Word/specs/add_dn_pd_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_B_DN_PD_MATCH ((uint16_t)0xD120u)
#define AM_CPU_OPCODE_ADD_W_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_W_DN_PD_MATCH ((uint16_t)0xD160u)

/*
 * ADD.L (d16,An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the FOURTH ADD addressing-mode mechanism - Displacement,
 * mirroring MOVE's own R0037 establishment pattern. Deliberately
 * scoped to `.L` only, read direction only, mirroring R0059's/R0063's/
 * R0066's own "long first, new mechanism in isolation" pattern.
 *
 * *** THE FIRST ADD MECHANISM WITH AN EXTENSION WORD ***: every ADD
 * mechanism so far (plain indirect, postincrement, predecrement) has
 * had NO extension word - the effective address was always computed
 * directly from a register. Displacement introduces a 16-bit signed
 * extension word (the displacement itself) fetched at `pc+2`,
 * immediately following the opcode word - the first time `pc`
 * advances by 4 (opcode word + one extension word) instead of 2 for
 * any ADD Release.
 *
 * Same MASK shape (`0xF1F8`) as every ADD row so far - only the
 * effective-address MODE field changes, from `010` (plain indirect,
 * R0059) to `101` (displacement). `AM_CPU_OPCODE_ADD_L_DI_DN_MATCH =
 * 0xD0A8` (from `0xD090`, changing bits 5-3: `010` -> `101` - the
 * ea-mode field's own raw contribution is `mode_value * 8`, so moving
 * from mode 2 to mode 5 adds `3*8 = 0x18`). Verified via direct bit
 * construction and cross-checked against the cached Musashi
 * opcode-table row (the general `add 32 er .` catch-all, allowed-ea
 * legend `A+-DXWLdxI` - the `D` letter confirms `(d16,An)` as a legal
 * source class, no dedicated named row needed).
 *
 * EFFECTIVE ADDRESS: reused UNCHANGED from MOVE's own R0037 formula -
 * `read_address_register(cpu, reg_an) + sign_extend(displacement)`,
 * where the displacement is fetched via `am_memory_read16` at
 * `cpu->pc + 2` BEFORE the base is read (order does not affect the
 * result here, since neither operation can modify the other's input,
 * but the extension-word read is attempted first so its own failure
 * is detected before any other work).
 *
 * TWO fallible Memory operations (the extension-word read AND the
 * effective-address read) - a genuinely new failure shape for ADD:
 * on EITHER failure, `cpu` is left completely unmodified and `pc` is
 * NOT advanced, even if the extension word was already read
 * successfully - nothing commits until BOTH reads succeed. Mirrors
 * MOVE's own R0037 finding exactly.
 *
 * CCR: IDENTICAL formula to R0059's own plain-indirect finding -
 * re-confirmed, not assumed, that an extension-word-derived effective
 * address changes nothing about how the fetched value composes with
 * ADD's own V/C/X computation.
 *
 * No A7 exception: Displacement addressing has NO auto-modify side
 * effect at all - neither the postincrement (R0065) nor the
 * predecrement (R0068) A7 exception applies here, confirmed explicitly
 * rather than silently omitted.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word) - the FIRST ADD mechanism to advance by more than 2.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/Dn,Dn rows
 * (different ea-mode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 66th
 * consecutive Release. `read_address_register` (R0025) is reused
 * unchanged; the extension-word-plus-effective-address computation
 * shape is reused unchanged from MOVE's own R0037 - a data-flow-level
 * composition of already-proven pieces (ADR-0005's own CPU-Memory
 * interaction is unaffected by a handler calling `am_memory_read16`
 * then `am_memory_read32`), not a new subsystem relationship or
 * dispatch shape. See
 * releases/R0069_CPU_Add_Displacement/specs/add_di_dn_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_L_DI_DN_MATCH ((uint16_t)0xD0A8u)

/*
 * ADD.L Dn,(d16,An) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0069's own write-direction mirror - a read-modify-write
 * (like R0060's own plain-indirect finding) PLUS the extension-word
 * fetch R0069 already established. Same MASK shape (`0xF1F8`), opmode
 * `110` (long, `Dn,<ea>`, same as R0060) combined with ea-mode `101`
 * (displacement, same as R0069). `AM_CPU_OPCODE_ADD_L_DN_DI_MATCH =
 * 0xD1A8` (from R0060's own `0xD190`, the identical `+0x18` ea-mode
 * step R0069 already used deriving `0xD0A8` from `0xD090`). Verified
 * via direct bit construction and cross-checked against the cached
 * Musashi opcode-table row (the general `add 32 re .` catch-all,
 * allowed-ea legend `A+-DXWL...` - the `D` letter confirms
 * `(d16,An)` as a legal destination class too).
 *
 * *** THREE FALLIBLE MEMORY OPERATIONS - A GENUINELY NEW COUNT FOR
 * ADD ***: the extension-word read (attempted FIRST, at `pc+2`), then
 * the destination read (at the extension-word-derived effective
 * address), then the destination write (at that SAME address). On ANY
 * of the three failing, `cpu` is left completely unmodified and `pc`
 * is NOT advanced - nothing commits until ALL THREE succeed. In this
 * project's own flat Memory model, the destination read and write
 * share one bounds check at one address, so (mirroring R0060's/
 * R0064's/R0067's own equivalent finding) a genuinely separate "read
 * succeeds, write fails" scenario does not exist - only the extension-
 * word-read failure and the destination-read failure are independently
 * reachable.
 *
 * CCR: identical formula to R0060's own finding, unaffected by the
 * extension-word-derived address - re-confirmed via a four-quadrant
 * matrix.
 *
 * No A7 exception: Displacement addressing has no auto-modify side
 * effect in either direction.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word), identical to R0069's own read-direction finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement-read/Dn,Dn rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 67th
 * consecutive Release. `read_address_register` (R0025) is reused
 * unchanged, now combined with a read-modify-write AND an extension-
 * word fetch for the first time - a data-flow-level composition of
 * two already-proven mechanisms (R0060's own read-modify-write shape,
 * R0069's own extension-word-first ordering), not a new subsystem
 * relationship or dispatch shape. See
 * releases/R0070_CPU_Add_Displacement_Write/specs/add_dn_di_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_L_DN_DI_MATCH ((uint16_t)0xD1A8u)

/*
 * ADD.B (d16,An),Dn / ADD.W (d16,An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0069's own byte/word second wave
 * for the READ direction, mirroring R0065's/R0068's own analogous
 * byte/word waves for postincrement/predecrement.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0069), ea-mode stays `101`
 * (displacement). `AM_CPU_OPCODE_ADD_B_DI_DN_MATCH = 0xD028` (from
 * R0061's own `0xD010`, the identical `+0x18` ea-mode step R0069
 * already used deriving `0xD0A8` from `0xD090`).
 * `AM_CPU_OPCODE_ADD_W_DI_DN_MATCH = 0xD068` (from R0061's own
 * `0xD050`, same `+0x18` step). Verified via direct bit construction
 * and cross-checked against the cached Musashi opcode-table source
 * (the general `add 8/16 er .` catch-all rows, allowed-ea legend
 * `A+-DXWLdxI` - the `D` letter confirms `(d16,An)` as a legal source
 * class at these sizes too).
 *
 * No A7 exception: Displacement addressing has no auto-modify side
 * effect at any size, so neither the postincrement (R0065) nor the
 * predecrement (R0068) A7 exception applies here - re-confirmed
 * explicitly for completeness, trivially, rather than silently
 * omitted.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down.
 *
 * CCR: R0013's own ADD.B/W formula reused unchanged, re-confirmed via
 * a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word) at every size, identical to R0069's own `.L`
 * finding.
 *
 * TWO fallible Memory operations per size (extension word, then the
 * source read) - identical shape to R0069's own `.L`-size finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect-byte/word/postincrement-byte/word/
 * predecrement-byte/word/displacement-long/Dn,Dn rows (different
 * ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 68th
 * consecutive Release. See
 * releases/R0071_CPU_Add_Displacement_Byte_Word/specs/add_di_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_B_DI_DN_MATCH ((uint16_t)0xD028u)
#define AM_CPU_OPCODE_ADD_W_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_W_DI_DN_MATCH ((uint16_t)0xD068u)

/*
 * ADD.B Dn,(d16,An) / ADD.W Dn,(d16,An) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0070's own byte/word second wave
 * for the WRITE (read-modify-write-plus-extension-word) direction,
 * mirroring R0065's/R0068's own analogous byte/word waves for
 * postincrement/predecrement write.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0070), ea-mode stays `101`
 * (displacement). `AM_CPU_OPCODE_ADD_B_DN_DI_MATCH = 0xD128` (from
 * R0062's own `0xD110`, the identical `+0x18` ea-mode step R0070
 * already used deriving `0xD1A8` from `0xD190`).
 * `AM_CPU_OPCODE_ADD_W_DN_DI_MATCH = 0xD168` (from R0062's own
 * `0xD150`, same `+0x18` step). Verified via direct bit construction
 * and cross-checked against the cached Musashi opcode-table source
 * (the general `add 8/16 re .` catch-all rows, allowed-ea legend
 * `A+-DXWL...` - the `D` letter confirms `(d16,An)` as a legal
 * destination class too).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that
 * both forms are genuine READ-MODIFY-WRITE at their own narrow width -
 * a direct `m68ki_read_8`/`write_8` (or `_16`) pair at the extension-
 * word-derived effective address, NOT a wider 32-bit read/write
 * masked down.
 *
 * *** ORDERING, unchanged from R0070's own `.L`-size finding: the
 * extension word is read FIRST (at `pc+2`), then the read-modify-write
 * happens at the resulting effective address - THREE fallible Memory
 * operations per size (extension word, destination read, destination
 * write).
 *
 * No A7 exception at either size, for the same reason as the read
 * direction above.
 *
 * THREE distinct outcomes per size, each with its own dedicated test,
 * mirroring R0070's own `.L`-size set.
 *
 * CCR: R0013's own byte/word ADD formula reused unchanged, re-confirmed
 * via a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word) at every size.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect-byte/word-write/postincrement-byte/
 * word-write/predecrement-byte/word-write/displacement-long-write/
 * Dn,Dn rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 69th
 * consecutive Release. WITH THIS PAIR, ADD's own Displacement
 * mechanism is 100% COMPLETE at all three sizes, both directions - the
 * FOURTH ADD addressing-mode mechanism (after plain Address Register
 * Indirect, Postincrement, and Predecrement) to reach that state. See
 * releases/R0071_CPU_Add_Displacement_Byte_Word/specs/add_dn_di_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_B_DN_DI_MATCH ((uint16_t)0xD128u)
#define AM_CPU_OPCODE_ADD_W_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_W_DN_DI_MATCH ((uint16_t)0xD168u)

/*
 * ADD.L (d8,An,Xn),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the FIFTH ADD addressing-mode mechanism - Indexed,
 * mirroring MOVE's own R0041 establishment pattern. Deliberately
 * scoped to `.L` only, read direction only, mirroring R0059's/R0063's/
 * R0066's/R0069's own "long first, new mechanism in isolation"
 * pattern.
 *
 * Same MASK shape (`0xF1F8`) as every ADD row so far - only the
 * effective-address MODE field changes, from `010` (plain indirect,
 * R0059) to `110` (indexed). `AM_CPU_OPCODE_ADD_L_IX_DN_MATCH =
 * 0xD0B0` (from `0xD090`, changing bits 5-3: `010` -> `110` - the
 * ea-mode field's own raw contribution is `mode_value * 8`, so moving
 * from mode 2 to mode 6 adds `4*8 = 0x20`). Verified via direct bit
 * construction and cross-checked against the cached Musashi
 * opcode-table row (the general `add 32 er .` catch-all, allowed-ea
 * legend `A+-DXWLdxI` - the `X` letter confirms `(d8,An,Xn)` as a
 * legal source class).
 *
 * *** THE BRIEF EXTENSION WORD FORMAT - REUSED UNCHANGED FROM MOVE'S
 * OWN R0041 FINDING, RE-VERIFIED FRESH AGAINST THE CACHED MUSASHI
 * SOURCE RATHER THAN ASSUMED TO TRANSFER MERELY BECAUSE BOTH ARE
 * "EXTENSION-WORD MECHANISMS" ***: a genuinely DIFFERENT shape from
 * Displacement's own simple 16-bit signed field (R0069). The 16-bit
 * extension word (fetched at `pc+2`, same as Displacement) packs FOUR
 * sub-fields: bit 15 = index register type (0=Dn, 1=An), bits 14-12 =
 * index register number, bit 11 = index size (0=sign-extended word,
 * 1=full long), bits 7-0 = an 8-bit signed displacement (bits 10-8 are
 * always zero on the plain MC68000, no scale factor). The effective
 * address is a THREE-TERM SUM: `An + Xn(sign-extended per its own size
 * bit) + sign-extend(8-bit displacement)`.
 *
 * `read_address_register` (R0025) is reused unchanged for BOTH the
 * base register AND (when the index type bit selects an address
 * register) the index register itself - confirming this helper is
 * reusable even when called twice in the same handler for two
 * DIFFERENT register roles.
 *
 * TWO fallible Memory operations (the extension-word read AND the
 * effective-address read) - identical failure shape to R0069's own
 * Displacement finding: on EITHER failure, `cpu` is left completely
 * unmodified and `pc` is NOT advanced.
 *
 * CCR: IDENTICAL formula to R0059's own plain-indirect finding.
 *
 * No A7 exception on the BASE register (no auto-modify at all, same
 * as Displacement). The INDEX register CAN independently be A7 -
 * `read_address_register`'s own existing A7-aliasing (usp/ssp) applies
 * identically whether the register plays the base role or the index
 * role, re-confirmed via a dedicated test.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word), identical to Displacement's own finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement/Dn,Dn rows (different ea-mode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 70th
 * consecutive Release. `read_address_register` (R0025) and MOVE's own
 * R0041 brief-extension-word decode are reused unchanged - a
 * data-flow-level composition of already-proven pieces, not a new
 * subsystem relationship or dispatch shape. See
 * releases/R0072_CPU_Add_Indexed/specs/add_ix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_L_IX_DN_MATCH ((uint16_t)0xD0B0u)

/*
 * ADD.L Dn,(d8,An,Xn) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0072's own write-direction mirror - a read-modify-write
 * (like R0060's own plain-indirect finding) PLUS the brief-extension-
 * word fetch R0072 already established. Same MASK shape (`0xF1F8`),
 * opmode `110` (long, `Dn,<ea>`, same as R0060) combined with ea-mode
 * `110` (indexed, same as R0072). `AM_CPU_OPCODE_ADD_L_DN_IX_MATCH =
 * 0xD1B0` (from R0060's own `0xD190`, the identical `+0x20` ea-mode
 * step R0072 already used deriving `0xD0B0` from `0xD090`). Verified
 * via direct bit construction and cross-checked against the cached
 * Musashi opcode-table row (the general `add 32 re .` catch-all,
 * allowed-ea legend `A+-DXWL...` - the `X` letter confirms
 * `(d8,An,Xn)` as a legal destination class too).
 *
 * *** THREE FALLIBLE MEMORY OPERATIONS, mirroring R0070's own
 * Displacement-write finding structurally ***: the extension-word read
 * (attempted FIRST, at `pc+2`), then the destination read (at the
 * three-term-sum effective address), then the destination write (at
 * that SAME address). On ANY of the three failing, `cpu` is left
 * completely unmodified and `pc` is NOT advanced. In this project's
 * own flat Memory model, the destination read and write share one
 * bounds check at one address, so (mirroring R0060's/R0064's/R0067's/
 * R0070's own equivalent finding) a genuinely separate "read succeeds,
 * write fails" scenario does not exist.
 *
 * CCR: identical formula to R0060's own finding, unaffected by the
 * indexed effective address - re-confirmed via a four-quadrant matrix.
 *
 * No A7 exception on the BASE register (no auto-modify in either
 * direction); the INDEX register can independently be A7, re-confirmed
 * via a dedicated test in both privilege modes, mirroring R0072's own
 * read-direction finding.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word), identical to R0072's own read-direction finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement/indexed-read/Dn,Dn rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 71st
 * consecutive Release. `read_address_register` (R0025) is reused
 * unchanged, now combined with a read-modify-write AND a brief-
 * extension-word fetch for the first time - a data-flow-level
 * composition of two already-proven mechanisms (R0060's own
 * read-modify-write shape, R0072's own brief-extension-word-first
 * ordering), not a new subsystem relationship or dispatch shape. See
 * releases/R0073_CPU_Add_Indexed_Write/specs/add_dn_ix_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_L_DN_IX_MATCH ((uint16_t)0xD1B0u)

/*
 * ADD.B (d8,An,Xn),Dn / ADD.W (d8,An,Xn),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0072's own byte/word second wave
 * for the READ direction, mirroring R0061's/R0065's/R0068's/R0071's
 * own analogous byte/word waves for the prior mechanisms.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0072), ea-mode stays `110`
 * (indexed). `AM_CPU_OPCODE_ADD_B_IX_DN_MATCH = 0xD030` (from R0061's
 * own `0xD010`, the identical `+0x20` ea-mode step R0072 already used
 * deriving `0xD0B0` from `0xD090`). `AM_CPU_OPCODE_ADD_W_IX_DN_MATCH =
 * 0xD070` (from R0061's own `0xD050`, same `+0x20` step). Verified via
 * direct bit construction and cross-checked against the cached
 * Musashi opcode-table source (the general `add 8/16 er .` catch-all
 * rows, allowed-ea legend `A+-DXWLdxI` - the `X` letter confirms
 * `(d8,An,Xn)` as a legal source class at these sizes too).
 *
 * No A7 exception at either size: Indexed addressing has no
 * auto-modify side effect at all - neither the postincrement (R0065)
 * nor the predecrement (R0068) A7 exception applies here, for EITHER
 * the base or the index register, re-confirmed explicitly.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down.
 *
 * CCR: R0013's own ADD.B/W formula reused unchanged, re-confirmed via
 * a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word) at every size, identical to R0072's own `.L` finding.
 *
 * TWO fallible Memory operations per size (extension word, then the
 * source read) - identical shape to R0072's own `.L`-size finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement-byte/word/indexed-long/Dn,Dn rows (different ea-mode
 * or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 72nd
 * consecutive Release. See
 * releases/R0074_CPU_Add_Indexed_Byte_Word/specs/add_ix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_B_IX_DN_MATCH ((uint16_t)0xD030u)
#define AM_CPU_OPCODE_ADD_W_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_W_IX_DN_MATCH ((uint16_t)0xD070u)

/*
 * ADD.B Dn,(d8,An,Xn) / ADD.W Dn,(d8,An,Xn) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0073's own byte/word second wave
 * for the WRITE (read-modify-write-plus-brief-extension-word)
 * direction, mirroring R0061's/R0065's/R0068's/R0071's own analogous
 * byte/word waves for the prior mechanisms' own write direction.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0073), ea-mode stays `110`
 * (indexed). `AM_CPU_OPCODE_ADD_B_DN_IX_MATCH = 0xD130` (from R0062's
 * own `0xD110`, the identical `+0x20` ea-mode step R0073 already used
 * deriving `0xD1B0` from `0xD190`). `AM_CPU_OPCODE_ADD_W_DN_IX_MATCH =
 * 0xD170` (from R0062's own `0xD150`, same `+0x20` step). Verified via
 * direct bit construction and cross-checked against the cached
 * Musashi opcode-table source (the general `add 8/16 re .` catch-all
 * rows, allowed-ea legend `A+-DXWL...` - the `X` letter confirms
 * `(d8,An,Xn)` as a legal destination class too).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that
 * both forms are genuine READ-MODIFY-WRITE at their own narrow width -
 * a direct `m68ki_read_8`/`write_8` (or `_16`) pair at the
 * three-term-sum effective address, NOT a wider 32-bit read/write
 * masked down.
 *
 * *** ORDERING, unchanged from R0073's own `.L`-size finding: the
 * brief extension word is read FIRST (at `pc+2`), and the
 * read-modify-write happens at the resulting effective address -
 * THREE fallible Memory operations per size (extension word,
 * destination read, destination write).
 *
 * No A7 exception at either size, for the same reason as the read
 * direction above - re-confirmed for both the base and index register
 * roles on the write-back direction too.
 *
 * CCR: R0013's own byte/word ADD formula reused unchanged, re-confirmed
 * via a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word) at every size.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect-byte/word-write/postincrement-byte/
 * word-write/predecrement-byte/word-write/displacement-byte/word-
 * write/indexed-long-write/Dn,Dn rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 73rd
 * consecutive Release. WITH THIS PAIR, ADD's own Indexed mechanism is
 * 100% COMPLETE at all three sizes, both directions - the FIFTH ADD
 * addressing-mode mechanism to reach that state at every size,
 * closing out ADD's own addressing-mode surface HALFWAY (five of ten
 * total mechanisms) at every size each supports. See
 * releases/R0074_CPU_Add_Indexed_Byte_Word/specs/add_dn_ix_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_B_DN_IX_MATCH ((uint16_t)0xD130u)
#define AM_CPU_OPCODE_ADD_W_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADD_W_DN_IX_MATCH ((uint16_t)0xD170u)

/*
 * ADD.L (xxx).W,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the SIXTH ADD addressing-mode mechanism - Absolute Short,
 * mirroring MOVE's own R0045 establishment pattern. Deliberately
 * scoped to `.L` only, read direction only, mirroring R0059's/R0063's/
 * R0066's/R0069's/R0072's own "long first, new mechanism in isolation"
 * pattern. THE FIRST ADD MECHANISM LIVING IN MC68000 ADDRESSING MODE
 * 111 (the "extended" mode).
 *
 * *** A NEW MASK SHAPE: unlike every prior ADD addressing-mode row
 * (ea-mode 010 through 110), whose own low 3 bits (the An/Xn register
 * field) were always WILDCARDED, this mode's own low 3 bits are a
 * SUB-MODE SELECTOR (000 = absolute short, 001 = absolute long,
 * 010/011 = PC-relative forms, 100 = immediate) - a FIXED part of the
 * pattern, not a variable register - re-verified fresh via direct
 * inspection of MOVE's own R0045 finding rather than assumed to
 * transfer merely because both are ADD/MOVE. `AM_CPU_OPCODE_ADD_L_AW_DN_MASK
 * = 0xF1FF` (not `0xF1F8` - the low 3 bits are now FIXED, distinguishing
 * this sub-form from absolute long/PC-relative/immediate, all of which
 * share the same mode-111 top bits; the opmode field bits 8-6 and the
 * destination register field bits 11-9 remain wildcarded, exactly as
 * MOVE's own R0045 finding established). `AM_CPU_OPCODE_ADD_L_AW_DN_MATCH
 * = 0xD0B8` (opmode `010`, long `<ea>,Dn`, same as R0059, combined
 * with ea-mode `111` and sub-mode `000`). Verified via direct bit
 * construction and cross-checked against the cached Musashi
 * opcode-table row (the general `add 32 er .` catch-all, allowed-ea
 * legend `A+-DXWLdxI` - the `W` letter confirms absolute short as a
 * legal source class, no dedicated named row needed).
 *
 * Effective address = sign-extend(16-bit extension word) to 32 bits -
 * a real MC68000 hardware fact, reused unchanged from MOVE's own
 * R0045 finding. No `read_address_register` call at all - the first
 * ADD addressing-mode handler with zero register reads for its own
 * address computation.
 *
 * A7 ALIASING: NOT APPLICABLE. This is the first ADD addressing mode
 * where this is true by construction (no register operand at all),
 * a THIRD distinct reason (after "no auto-modify" for displacement/
 * indexed) for A7-independence.
 *
 * Two sequential fallible Memory reads (extension word, then effective
 * address), reapplying R0069's own two-step-fallible-read discipline
 * unchanged.
 *
 * CCR: IDENTICAL formula to R0059's own plain-indirect finding.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit extension word),
 * the same one-extension-word shape as Displacement's own `.L` form
 * (R0069), reapplied here with no register-addend term.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/Dn,Dn rows (different ea-mode or opmode) -
 * ADD's own FIRST SIX-sibling non-collision proof.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 74th
 * consecutive Release. ADR-0005 (CPU-Memory interaction) is unaffected
 * - the same `am_memory_read16`/`read32` primitives. ADR-0007 (opcode
 * dispatch table) is unaffected - one more row with its own MASK/MATCH
 * pair; a mode whose own low 3 bits happen to be fixed rather than
 * wildcarded is still exactly one row, decoded exactly like every
 * other row. See
 * releases/R0075_CPU_Add_Absolute_Short/specs/add_aw_dn_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_L_AW_DN_MATCH ((uint16_t)0xD0B8u)

/*
 * ADD.L Dn,(xxx).W (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of ADD.L (xxx).W,Dn (R0075)
 * above - a read-modify-write, reapplying R0070's own displacement-
 * write shape (extension word fetched FIRST, then a read-modify-write
 * at the resulting effective address) but with R0075's own no-base-
 * register address computation instead of R0070's own base-plus-
 * displacement formula.
 *
 * *** SAME MASK SHAPE AS R0075, NOT MOVE's OWN WRITE-DIRECTION SHAPE
 * ***: re-verified fresh rather than assumed - MOVE's own write
 * direction (`AM_CPU_OPCODE_MOVE_L_DN_AW_MASK = 0xFFF8`) needed a
 * COMPLETELY DIFFERENT mask because MOVE's own opcode format packs
 * TWO independent addressing fields (source mode/register AND
 * destination mode/register) into one opcode word, so Dn-as-source and
 * absolute-short-as-destination occupy structurally different bit
 * positions than MOVE's own read direction. ADD has no such second
 * field: Dn always lives in bits 11-9 and `<ea>` always lives in bits
 * 5-3/2-0, in EITHER direction - only the opmode field (bits 8-6)
 * changes to select direction, exactly the same pattern R0060/R0067/
 * R0070/R0073 already established for every prior ADD mechanism.
 * `AM_CPU_OPCODE_ADD_L_DN_AW_MASK = 0xF1FF` (identical to R0075's own
 * mask - unchanged). `AM_CPU_OPCODE_ADD_L_DN_AW_MATCH = 0xD1B8` (from
 * R0075's own `0xD0B8`, the identical `+0x100` opmode step R0060 first
 * used deriving `0xD190` from `0xD090` - opmode `010` to `110`).
 * Verified via direct bit construction and cross-checked against the
 * cached Musashi opcode-table row (the general `add 32 re .` catch-all,
 * allowed-ea legend includes `W` for absolute short as a legal
 * destination class).
 *
 * Effective address: identical formula to R0075's own read direction -
 * `sign_extend(extension word)` IS the address, no base register read
 * at all, reused unchanged.
 *
 * THREE fallible Memory operations (extension word, destination read,
 * destination write), mirroring R0070's/R0073's own three-operation
 * write-direction shape. On ANY failure, `cpu` (including Dn, which is
 * never touched by this direction) is left completely unmodified and
 * `pc` is NOT advanced.
 *
 * A7 aliasing: NOT APPLICABLE, same THIRD reason as R0075's own read
 * direction - no register operand whatsoever, not even as a
 * destination base.
 *
 * CCR: IDENTICAL formula to R0060's own read-modify-write finding.
 *
 * PC advancement: pc += 4, same as R0075's own read direction.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/Dn,Dn/R0075's-own-read-direction rows (different
 * ea-mode, opmode, or both).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 75th
 * consecutive Release. ADR-0005/ADR-0007 unaffected, same reasoning as
 * R0075's own doc comment. See
 * releases/R0076_CPU_Add_Absolute_Short_Write/specs/add_dn_aw_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_L_DN_AW_MATCH ((uint16_t)0xD1B8u)

/*
 * ADD.B (xxx).W,Dn / ADD.W (xxx).W,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0075's own byte/word second wave
 * for the read direction, mirroring R0061's/R0065's/R0068's/R0071's/
 * R0074's own analogous byte/word waves for the prior five mechanisms.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0075), ea-mode/sub-mode stay
 * `111`/`000` (absolute short). `AM_CPU_OPCODE_ADD_B_AW_DN_MATCH =
 * 0xD038` (from R0075's own `0xD0B8`, subtracting the `010` opmode's
 * own `0x80` contribution - opmode occupies bits 8-6, weight `0x40`
 * per step, so byte's own `000` contributes `0x00`).
 * `AM_CPU_OPCODE_ADD_W_AW_DN_MATCH = 0xD078` (word's own `001`
 * contributes `0x40`). Verified via direct bit construction (cross-
 * checked against R0061's own AI-mode finding: `0xD090` [long, AI] -
 * `0x80` = `0xD010` [byte, AI], matching `AM_CPU_OPCODE_ADD_B_AI_DN_MATCH`
 * exactly - the same `0x40`-per-opmode-step arithmetic, independently
 * confirmed at a different ea-mode) and against the cached Musashi
 * opcode-table source (the general `add 8/16 er .` catch-all rows,
 * allowed-ea legend includes `W` for absolute short at these sizes
 * too).
 *
 * No register operand at all, no A7 involvement whatsoever, at either
 * size - re-confirmed explicitly (not silently omitted), the same
 * THIRD reason as R0075's own `.L` finding: there is no register to
 * begin with.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down.
 *
 * CCR: R0013's own ADD.B/W formula reused unchanged, re-confirmed via
 * a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit absolute-address
 * extension word) at every size, identical to R0075's own `.L`
 * finding.
 *
 * TWO fallible Memory operations per size (extension word, then the
 * effective-address read) - identical shape to R0075's own `.L`-size
 * finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement/indexed-byte/word/absolute-short-long/Dn,Dn rows
 * (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 76th
 * consecutive Release. See
 * releases/R0077_CPU_Add_Absolute_Short_Byte_Word/specs/add_aw_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_B_AW_DN_MATCH ((uint16_t)0xD038u)
#define AM_CPU_OPCODE_ADD_W_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_W_AW_DN_MATCH ((uint16_t)0xD078u)

/*
 * ADD.B Dn,(xxx).W / ADD.W Dn,(xxx).W (Motorola MC68000 Family
 * Programmer's Reference Manual): R0076's own byte/word second wave
 * for the WRITE (read-modify-write-plus-extension-word, no base
 * register) direction, mirroring R0062's/R0065's/R0068's/R0071's/
 * R0074's own analogous byte/word waves for the prior mechanisms' own
 * write direction.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0076), ea-mode/sub-mode stay
 * `111`/`000`. `AM_CPU_OPCODE_ADD_B_DN_AW_MATCH = 0xD138` (from
 * R0076's own `0xD1B8`, the identical `0x40`-per-opmode-step
 * arithmetic: `100`'s own contribution is `0x100`, vs `110`'s own
 * `0x180`, a `-0x80` step). `AM_CPU_OPCODE_ADD_W_DN_AW_MATCH = 0xD178`
 * (`101`'s own contribution is `0x140`, a `-0x40` step from `110`).
 * Verified via direct bit construction and cross-checked against the
 * cached Musashi opcode-table source (the general `add 8/16 re .`
 * catch-all rows, allowed-ea legend includes `W` for absolute short as
 * a legal destination class too).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that
 * both forms are genuine READ-MODIFY-WRITE at their own narrow width -
 * a direct `m68ki_read_8`/`write_8` (or `_16`) pair at the
 * sign-extended-extension-word effective address, NOT a wider 32-bit
 * read/write masked down.
 *
 * *** ORDERING, unchanged from R0076's own `.L`-size finding: the
 * extension word is read FIRST (at `pc+2`), sign-extended directly to
 * the effective address (no register read at all), and the
 * read-modify-write happens there - THREE fallible Memory operations
 * per size (extension word, destination read, destination write).
 *
 * No register operand at all, no A7 involvement whatsoever, at either
 * size - re-confirmed for the write-back direction too, the same
 * reason as the read direction above.
 *
 * CCR: R0013's own byte/word ADD formula reused unchanged, re-confirmed
 * via a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit absolute-address
 * extension word) at every size.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect-byte/word-write/postincrement-byte/
 * word-write/predecrement-byte/word-write/displacement-byte/word-
 * write/indexed-byte/word-write/absolute-short-long-write/Dn,Dn rows
 * (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 76th
 * consecutive Release. WITH THIS PAIR, ADD's own Absolute Short
 * mechanism is 100% COMPLETE at all three sizes, both directions - the
 * SIXTH ADD addressing-mode mechanism to reach that state at every
 * size. See
 * releases/R0077_CPU_Add_Absolute_Short_Byte_Word/specs/add_dn_aw_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_B_DN_AW_MATCH ((uint16_t)0xD138u)
#define AM_CPU_OPCODE_ADD_W_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_W_DN_AW_MATCH ((uint16_t)0xD178u)

/*
 * ADD.L (xxx).L,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the SEVENTH ADD addressing-mode mechanism - Absolute Long,
 * MC68000 mode 111 with register-field sub-selector `001` (fixed,
 * distinct from Absolute Short's own `000`). Establishes the
 * mechanism first at `.L` size, read direction, mirroring MOVE's own
 * R0049 establishment pattern.
 *
 * Same MASK shape as R0075 (`0xF1FF`) - only the MATCH's own low 3
 * bits change from `000` to `001`. `AM_CPU_OPCODE_ADD_L_AL_DN_MATCH =
 * 0xD0B9` (from R0075's own `0xD0B8`, flipping bit 0 to select
 * sub-mode `001` instead of `000`). Verified via direct bit
 * construction and cross-checked against MOVE's own R0049 finding
 * (`AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH = 0x2039`, from its own
 * `AM_CPU_OPCODE_MOVE_L_AW_DN_MATCH = 0x2038` by the identical
 * bit-0 flip) and the cached Musashi opcode-table row (the general
 * `add 32 er .` catch-all, allowed-ea legend `A+-DXWLdxI` - the `L`
 * letter confirms absolute long as a legal source class).
 *
 * *** RE-VERIFIED, NOT ASSUMED: only TWO fallible Memory operations,
 * not three ***. A GENUINE FACT reused directly from MOVE's own R0049
 * finding: the 32-bit absolute address is read with a SINGLE
 * `am_memory_read32` call at `pc+2`, NOT two separate 16-bit reads
 * combined by hand - `am_memory_read32` already reads its own four
 * bytes most-significant-byte-first, exactly the real MC68000's own
 * big-endian instruction-stream convention for a 32-bit value spanning
 * two consecutive extension words. No sign-extension either - the
 * 32-bit value read directly IS the address, since it is already
 * full-width (unlike Absolute Short's own 16-bit value). This means
 * Absolute Long's own handler has only TWO fallible Memory operations
 * (the address-word read, then the effective-address read) for the
 * READ direction, the SAME count as every prior ADD read-direction
 * mechanism with an extension word (R0069/R0072/R0075) - NOT three, an
 * earlier speculation in this project's own Gate-0 planning notes
 * (`CPU_MILESTONE_STATE.md`, written before this Release's own direct
 * inspection of MOVE's own R0049 handler) is hereby corrected.
 *
 * PC advancement: pc += 6 (opcode word + FOUR bytes forming the 32-bit
 * absolute address) - a NEW advancement amount for ADD, never used
 * before in this project's own ADD family (every prior ADD addressing
 * mode used only pc += 2 or pc += 4), but already established by
 * MOVE's own R0049.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as Absolute
 * Short (R0075-R0077) - no register operand at all.
 *
 * CCR: IDENTICAL formula to R0059's own plain-indirect finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/Dn,Dn rows (different ea-mode,
 * sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 77th
 * consecutive Release. ADR-0005/ADR-0007 unaffected, same reasoning as
 * R0075's own doc comment - the handler's own two-sequential-fallible-
 * operation shape is instruction-level data flow, not a new dispatch
 * mechanism. See
 * releases/R0078_CPU_Add_Absolute_Long/specs/add_al_dn_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_L_AL_DN_MATCH ((uint16_t)0xD0B9u)

/*
 * ADD.L Dn,(xxx).L (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of ADD.L (xxx).L,Dn (R0078)
 * above - a read-modify-write, reapplying R0076's own extension-word-
 * first, no-base-register write-direction shape (established for
 * Absolute Short) with R0078's own single-32-bit-read Absolute Long
 * address formula.
 *
 * Same MASK shape as R0078, opmode substitution only: `AM_CPU_OPCODE_
 * ADD_L_DN_AL_MASK = 0xF1FF` (identical to R0078's own mask -
 * unchanged, re-confirming the pattern R0076 already established for
 * Absolute Short's own write direction: ADD's own single-`<ea>`-field
 * opcode format means the mask never changes between read and write
 * direction, UNLIKE MOVE's own Absolute Long write, whose own MASK
 * (`AM_CPU_OPCODE_MOVE_L_DN_AL_MASK = 0xFFF8`) genuinely differs from
 * its own read direction for the same two-independent-addressing-
 * field reason already established at Absolute Short). `AM_CPU_
 * OPCODE_ADD_L_DN_AL_MATCH = 0xD1B9` (from R0078's own `0xD0B9`, the
 * identical `+0x100` opmode step R0076 already used deriving `0xD1B8`
 * from `0xD0B8` - opmode `010` to `110`). Verified via direct bit
 * construction and cross-checked against the cached Musashi
 * opcode-table row (the general `add 32 re .` catch-all, allowed-ea
 * legend includes `L` for absolute long as a legal destination class).
 *
 * Effective address: identical single-`am_memory_read32`-call formula
 * to R0078's own read direction - no separate word-order assembly, no
 * sign-extension, reused unchanged.
 *
 * *** RE-VERIFIED, NOT ASSUMED: THREE fallible Memory operations
 * (address word, destination read, destination write) ***, the SAME
 * count R0076's own Absolute-Short-write mechanism used - confirmed
 * by direct inspection of MOVE's own `handle_move_l_dn_al` (R0050)
 * plus this project's own already-established read-modify-write
 * shape (R0060), not assumed to transfer merely because R0076 also
 * had three. MOVE's own write direction has only TWO fallible
 * operations (address word, then the plain write) because MOVE never
 * reads the destination's own old value first - ADD's own
 * read-modify-write semantic is what adds the third operation, a
 * project-specific (not MOVE-inherited) fact.
 *
 * A7 aliasing: NOT APPLICABLE, same by-construction reason as R0078's
 * own read direction - no register operand whatsoever.
 *
 * CCR: IDENTICAL formula to R0060's own read-modify-write finding.
 *
 * PC advancement: pc += 6, same as R0078's own read direction.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/absolute-long-read/Dn,Dn rows
 * (different ea-mode, sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 78th
 * consecutive Release. ADR-0005/ADR-0007 unaffected, same reasoning as
 * R0078's own doc comment. See
 * releases/R0079_CPU_Add_Absolute_Long_Write/specs/add_dn_al_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_L_DN_AL_MATCH ((uint16_t)0xD1B9u)

/*
 * ADD.B (xxx).L,Dn / ADD.W (xxx).L,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0078's own byte/word second wave
 * for the read direction, mirroring R0077's own analogous wave for
 * Absolute Short. Confirmed as a genuinely DISTINCT, legal MC68000
 * encoding (not redundant with Absolute Short) via direct inspection
 * of the cached Musashi opcode-table source: the general `add 8/16
 * er .` catch-all rows' own allowed-ea legend (`A+-DXWLdxI`) lists
 * `L` (absolute long) alongside `W` (absolute short) as separate
 * legal source classes at both narrow sizes.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0078), ea-mode/sub-mode stay
 * `111`/`001` (absolute long). `AM_CPU_OPCODE_ADD_B_AL_DN_MATCH =
 * 0xD039` (from R0078's own `0xD0B9`, subtracting the `010` opmode's
 * own `0x80` contribution). `AM_CPU_OPCODE_ADD_W_AL_DN_MATCH = 0xD079`
 * (word's own `001` contributes `0x40`). Verified via direct bit
 * construction, cross-checked against R0079's own write-direction
 * finding (`0xD039 + 6*0x40 = 0xD1B9`, matching R0079's own MATCH
 * exactly) and against the cached Musashi source.
 *
 * No register operand at all, no A7 involvement whatsoever, at either
 * size - re-confirmed explicitly, the same by-construction reason as
 * R0078's own `.L` finding.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down.
 *
 * CCR: R0013's own ADD.B/W formula reused unchanged, re-confirmed via
 * a representative overflow quadrant per size (per the project's own
 * established byte/word-wave economy).
 *
 * PC advancement: pc += 6 (opcode word + four address bytes) at every
 * size, identical to R0078's own `.L` finding - the FIRST ADD
 * byte/word wave to advance by 6 rather than 4.
 *
 * TWO fallible Memory operations per size (address word, then the
 * effective-address read) - identical shape to R0078's own `.L`-size
 * finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/absolute-long-`.L`/Dn,Dn rows
 * (different ea-mode, sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 79th
 * consecutive Release. See
 * releases/R0080_CPU_Add_Absolute_Long_Byte_Word/specs/add_al_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_B_AL_DN_MATCH ((uint16_t)0xD039u)
#define AM_CPU_OPCODE_ADD_W_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_W_AL_DN_MATCH ((uint16_t)0xD079u)

/*
 * ADD.B Dn,(xxx).L / ADD.W Dn,(xxx).L (Motorola MC68000 Family
 * Programmer's Reference Manual): R0079's own byte/word second wave
 * for the WRITE (read-modify-write-plus-single-32-bit-read) direction,
 * mirroring R0077's own analogous wave for Absolute Short's own write
 * direction.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0079), ea-mode/sub-mode stay
 * `111`/`001`. `AM_CPU_OPCODE_ADD_B_DN_AL_MATCH = 0xD139` (from
 * R0079's own `0xD1B9`, the identical `0x40`-per-opmode-step
 * arithmetic: `100`'s own contribution is `0x100`, vs `110`'s own
 * `0x180`, a `-0x80` step). `AM_CPU_OPCODE_ADD_W_DN_AL_MATCH = 0xD179`
 * (`101`'s own contribution is `0x140`, a `-0x40` step). Verified via
 * direct bit construction and cross-checked against the cached
 * Musashi opcode-table source (the general `add 8/16 re .` catch-all
 * rows, allowed-ea legend includes `L` for absolute long as a legal
 * destination class too).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that
 * both forms are genuine READ-MODIFY-WRITE at their own narrow width.
 *
 * *** ORDERING, unchanged from R0079's own `.L`-size finding: the
 * 32-bit address is read FIRST (via a single `am_memory_read32` call
 * at `pc+2`), and the read-modify-write happens there - THREE fallible
 * Memory operations per size (address word, destination read,
 * destination write).
 *
 * No register operand at all, no A7 involvement whatsoever, at either
 * size - re-confirmed for the write-back direction too.
 *
 * CCR: R0013's own byte/word ADD formula reused unchanged, re-confirmed
 * via a representative overflow quadrant per size.
 *
 * PC advancement: pc += 6 at every size.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect-byte/word-write/postincrement-byte/
 * word-write/predecrement-byte/word-write/displacement-byte/word-
 * write/indexed-byte/word-write/absolute-short-byte/word-write/
 * absolute-long-`.L`-write/Dn,Dn rows (different ea-mode, sub-mode, or
 * opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 79th
 * consecutive Release. WITH THIS PAIR, ADD's own Absolute Long
 * mechanism is 100% COMPLETE at all three sizes, both directions - the
 * SEVENTH ADD addressing-mode mechanism to reach that state at every
 * size. See
 * releases/R0080_CPU_Add_Absolute_Long_Byte_Word/specs/add_dn_al_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_B_DN_AL_MATCH ((uint16_t)0xD139u)
#define AM_CPU_OPCODE_ADD_W_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_W_DN_AL_MATCH ((uint16_t)0xD179u)

/*
 * ADD.L (d16,PC),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the EIGHTH ADD addressing-mode mechanism - Program Counter
 * Indirect with Displacement, MC68000 mode 111 with register-field
 * sub-selector `010`. Mirrors MOVE's own R0053 establishment pattern.
 * Established first (and, per real MC68000 hardware, ONLY - see
 * below) at `.L` size, read direction.
 *
 * Same MASK shape as R0075/R0078 (`0xF1FF`) - only the MATCH's own low
 * 3 bits change to `010`. `AM_CPU_OPCODE_ADD_L_PCDI_DN_MATCH = 0xD0BA`
 * (from R0078's own `0xD0B9`, continuing the identical sub-mode-
 * increments-by-1 arithmetic already confirmed at both the MOVE
 * (`0x2038`->`0x2039`->`0x203A`) and ADD (`0xD0B8`->`0xD0B9`) mnemonic
 * boundaries). Verified via direct bit construction and cross-checked
 * against the cached Musashi opcode-table source (the general
 * `add 32 er .` catch-all row, allowed-ea legend `A+-DXWLdxI` - the
 * lowercase `d` letter confirms PC-relative displacement as a legal
 * source class).
 *
 * *** THE KEY NEW FACT, reused directly from MOVE's own R0053 finding,
 * verified there against Musashi's own C decode logic
 * (`m68ki_get_ea_pcdi`) rather than assumed here: the base value is
 * the address OF THE EXTENSION WORD ITSELF - `cpu->pc + 2`, the exact
 * same address already used as the extension-word READ LOCATION, now
 * ALSO reused as the arithmetic BASE. NOT the opcode word's own
 * address, and NOT the address of the following instruction.
 *
 * Effective address = (cpu->pc + 2) + sign-extend(16-bit displacement
 * read from that same address) - reapplying R0069's own extension-
 * word-read-then-sign-extend-then-add idiom unchanged, with `pc + 2`
 * substituted for `read_address_register(cpu, reg_an)`. No
 * `read_address_register` call at all - the base is the program
 * counter, not any entry in `cpu->d[]`/`cpu->a[]`, a genuinely NEW
 * register role for ADD (every prior ADD mechanism's own base, when
 * it had one, came from the A0-A7 file).
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
 * CONSTRUCTION, reused directly from MOVE's own R0053 finding: the
 * Motorola PRM does not permit PC-relative addressing modes as a
 * destination `<ea>` for ANY instruction, and Musashi's own opcode
 * table confirms this by omission - no `add ... pcdi d`-shaped
 * destination row exists anywhere. Every ADD addressing-mode
 * mechanism so far (R0059-R0080) established a read-direction Release
 * later mirrored by a write-direction Release - this mechanism
 * explicitly BREAKS that pattern, permanently, not merely "not yet
 * implemented."
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word), identical to Displacement addressing's own `.L`
 * form (R0069).
 *
 * A7 ALIASING: NOT APPLICABLE, for a different reason than Absolute
 * Short/Long (R0075-R0080): there is no An/Dn register operand of any
 * kind - the base is the program counter itself.
 *
 * Two sequential fallible Memory reads (extension word, then
 * effective address), reapplying R0069's own two-step-fallible-read
 * discipline unchanged.
 *
 * CCR: IDENTICAL formula to R0059's own plain-indirect finding.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/absolute-long/Dn,Dn rows
 * (different ea-mode, sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 80th
 * consecutive Release. ADR-0005/ADR-0007 unaffected - using `cpu->pc`
 * itself as an address-computation input is instruction semantics,
 * not a new CPU-Memory interaction shape, the same reasoning MOVE's
 * own R0053 doc comment already established. See
 * releases/R0081_CPU_Add_PC_Relative_Displacement/specs/add_pcdi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_L_PCDI_DN_MATCH ((uint16_t)0xD0BAu)

/*
 * ADD.B (d16,PC),Dn / ADD.W (d16,PC),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0081's own byte/word second wave
 * for the read direction - the ONLY remaining wave for this
 * mechanism, since it has no write direction to wave either (real
 * hardware forbids PC-relative destinations for any instruction,
 * confirmed at R0081). Mirrors R0061's/R0077's own analogous waves.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0081), ea-mode/sub-mode stay
 * `111`/`010`. `AM_CPU_OPCODE_ADD_B_PCDI_DN_MATCH = 0xD03A` (from
 * R0081's own `0xD0BA`, subtracting the `010` opmode's own `0x80`
 * contribution). `AM_CPU_OPCODE_ADD_W_PCDI_DN_MATCH = 0xD07A` (word's
 * own `001` contributes `0x40`). Verified via direct bit construction,
 * cross-checked against MOVE's own byte/word PC-relative-displacement
 * finding (`AM_CPU_OPCODE_MOVE_B_PCDI_DN_MATCH = 0x103A`,
 * `AM_CPU_OPCODE_MOVE_W_PCDI_DN_MATCH = 0x303A`, the identical
 * opmode-substitution step at the MOVE mnemonic boundary) and the
 * cached Musashi opcode-table source (the general `add 8/16 er .`
 * catch-all rows, allowed-ea legend includes lowercase `d` for
 * PC-relative displacement at both sizes too).
 *
 * Base formula unchanged from R0081's own `.L` finding: `(cpu->pc + 2)
 * + sign-extend(16-bit displacement)`. No `read_address_register`
 * call at any size - the base is the program counter itself.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down.
 *
 * CCR: R0013's own ADD.B/W formula reused unchanged, re-confirmed via
 * a representative overflow quadrant per size.
 *
 * PC advancement: pc += 4 at every size, identical to R0081's own `.L`
 * finding.
 *
 * TWO fallible Memory operations per size (extension word, then the
 * effective-address read) - identical shape to R0081's own `.L`-size
 * finding.
 *
 * A7 aliasing: NOT APPLICABLE at either size, same FOURTH distinct
 * reason as R0081's own `.L` finding - PC is architecturally separate
 * from the A0-A7 file entirely.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/absolute-long/pcdi-`.L`/Dn,Dn
 * rows (different ea-mode, sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 81st
 * consecutive Release. WITH THIS PAIR, ADD's own PC-Relative
 * Displacement mechanism is 100% COMPLETE - all three sizes, its own
 * ONLY direction - the EIGHTH ADD addressing-mode mechanism to reach
 * full completion. See
 * releases/R0082_CPU_Add_PC_Relative_Displacement_Byte_Word/specs/add_pcdi_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_B_PCDI_DN_MATCH ((uint16_t)0xD03Au)
#define AM_CPU_OPCODE_ADD_W_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_W_PCDI_DN_MATCH ((uint16_t)0xD07Au)

/*
 * ADD.L (d8,PC,Xn),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the NINTH ADD addressing-mode mechanism - Program Counter
 * Indirect with Index (8-Bit Displacement), MC68000 mode 111 with
 * register-field sub-selector `011`. Mirrors MOVE's own R0055
 * establishment pattern. Established first (and, per real MC68000
 * hardware, ONLY - see below) at `.L` size, read direction.
 *
 * Same MASK shape as R0081 (`0xF1FF`) - only the MATCH's own low 3
 * bits change to `011`. `AM_CPU_OPCODE_ADD_L_PCIX_DN_MATCH = 0xD0BB`
 * (from R0081's own `0xD0BA`, continuing the sub-mode-increments-by-1
 * arithmetic already confirmed across four successive steps at both
 * the MOVE (`0x2038`→`0x2039`→`0x203A`→`0x203B`) and ADD
 * (`0xD0B8`→`0xD0B9`→`0xD0BA`) mnemonic boundaries). Verified via
 * direct bit construction and cross-checked against the cached
 * Musashi opcode-table source (the general `add 32 er .` catch-all
 * row, allowed-ea legend `A+-DXWLdxI` - the lowercase `x` letter
 * confirms PC-relative indexed as a legal source class).
 *
 * *** THE BASE VALUE, reused directly from MOVE's own R0055 finding
 * (itself independently re-verified there against a SECOND Musashi
 * function, `m68ki_get_ea_pcix`, which delegates to the SAME
 * `m68ki_get_ea_ix` function R0041's own Indexed handler is grounded
 * in, passing `REG_PC` as the base parameter BY VALUE before its own
 * extension-word read advances it): the base is `cpu->pc + 2`, IDENTICAL
 * to R0081's own PC-relative Displacement base. Reused unchanged here
 * rather than re-derived, since this is a property of PC-relative
 * addressing in general, not specific to Displacement vs. Indexed.
 *
 * *** THE INDEX DECODE, reused directly from R0072's own Indexed
 * formula, confirmed at MOVE's own R0055 to be decoded IDENTICALLY
 * regardless of what the base itself is (the brief extension word's
 * own sub-fields - index register type, number, W/L size bit, and
 * signed 8-bit displacement - never depend on the base parameter):
 * effective address = (cpu->pc + 2) + Xn(sign-extended per its own
 * W/L bit) + sign-extend(8-bit displacement) - R0072's own three-term
 * sum, reapplied unchanged, with `cpu->pc + 2` substituted for
 * `read_address_register(cpu, reg_an)` as the BASE. `read_address_register`
 * is NOT called for the base (the base is the program counter), but
 * IS still called for the INDEX role, exactly as R0072's own handler
 * already does - the first ADD mechanism to combine "no register
 * base" with "a real register index" in one handler.
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
 * CONSTRUCTION, reused directly from MOVE's own R0055 finding (itself
 * confirmed fresh there, not merely assumed to transfer from R0053's
 * own `pcdi` finding, by grepping Musashi's own opcode table for the
 * absence of any `pcix`-destination row): the Motorola PRM does not
 * permit PC-relative addressing modes as a destination `<ea>` for ANY
 * instruction. Every ADD addressing-mode mechanism reached so far
 * except PC-relative Displacement (R0081) received a write-direction
 * mirror Release; this mechanism is the SECOND to permanently break
 * that pattern.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word), identical to R0072's own Indexed `.L` form and R0081's own
 * PC-relative Displacement `.L` form.
 *
 * A7 ALIASING: NOT APPLICABLE to the BASE (there is no base register
 * at all, same reason as R0081), but the INDEX register role - reused
 * from R0072 - CAN be A7, exactly as R0072's own dedicated A7-as-index
 * tests already establish; this transfers unchanged because the index
 * decode itself is unchanged.
 *
 * Two sequential fallible Memory reads (extension word, then effective
 * address), reapplying R0072's/R0081's own two-step-fallible-read
 * discipline unchanged.
 *
 * CCR: IDENTICAL formula to R0059's own plain-indirect finding.
 *
 * No adjacency hazard, and ADD's own FIRST NINE-sibling non-collision
 * proof: re-confirmed against ADDA (different opmode) and ADD's own
 * plain-indirect/postincrement/predecrement/displacement/indexed/
 * absolute-short/absolute-long/pcdi/Dn,Dn rows (different ea-mode,
 * sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 82nd
 * consecutive Release. ADR-0005/ADR-0007 unaffected - combining
 * R0072's own index-decode machinery with R0081's own program-
 * counter-as-base machinery is a data-flow-level composition of two
 * ALREADY-PROVEN mechanisms, not a new subsystem relationship or
 * dispatch shape. See
 * releases/R0083_CPU_Add_PC_Relative_Indexed/specs/add_pcix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_L_PCIX_DN_MATCH ((uint16_t)0xD0BBu)

/*
 * ADD.B (d8,PC,Xn),Dn / ADD.W (d8,PC,Xn),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0083's own byte/word second wave
 * for the read direction - the ONLY remaining wave for this
 * mechanism, since it has no write direction to wave either (real
 * hardware forbids PC-relative destinations for any instruction,
 * confirmed at R0081/R0083). Mirrors R0072's/R0082's own analogous
 * waves.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0083), ea-mode/sub-mode stay
 * `111`/`011`. `AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH = 0xD03B` (from
 * R0083's own `0xD0BB`, subtracting the `010` opmode's own `0x80`
 * contribution). `AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH = 0xD07B` (word's
 * own `001` contributes `0x40`). Verified via direct bit construction,
 * cross-checked against MOVE's own byte/word PC-relative-indexed
 * finding (`AM_CPU_OPCODE_MOVE_B_PCIX_DN_MATCH = 0x103B`,
 * `AM_CPU_OPCODE_MOVE_W_PCIX_DN_MATCH = 0x303B`, the identical
 * opmode-substitution step at the MOVE mnemonic boundary) and the
 * cached Musashi opcode-table source (the general `add 8/16 er .`
 * catch-all rows, allowed-ea legend includes lowercase `x` for
 * PC-relative indexed at both sizes too).
 *
 * Base/index formula unchanged from R0083's own `.L` finding:
 * `(cpu->pc + 2) + Xn(sign-extended per its own W/L bit) +
 * sign-extend(disp8)`. `read_address_register` is NOT called for the
 * base at any size, but IS still called for the INDEX role, exactly
 * as R0083's own `.L` finding already established.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down.
 *
 * CCR: R0013's own ADD.B/W formula reused unchanged, re-confirmed via
 * a representative overflow quadrant per size.
 *
 * PC advancement: pc += 4 at every size, identical to R0083's own `.L`
 * finding.
 *
 * TWO fallible Memory operations per size (extension word, then the
 * effective-address read) - identical shape to R0083's own `.L`-size
 * finding.
 *
 * A7 aliasing: NOT APPLICABLE to the base at either size, same reason
 * as R0083's own `.L` finding, but CAN still be the index register,
 * also unchanged.
 *
 * No adjacency hazard: re-confirmed against ADDA (different opmode)
 * and ADD's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/absolute-long/pcdi/pcix-`.L`/
 * Dn,Dn rows (different ea-mode, sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 83rd
 * consecutive Release. WITH THIS PAIR, ADD's own PC-Relative Indexed
 * mechanism is 100% COMPLETE - all three sizes, its own ONLY direction
 * - the NINTH ADD addressing-mode mechanism to reach full completion.
 * See
 * releases/R0084_CPU_Add_PC_Relative_Indexed_Byte_Word/specs/add_pcix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH ((uint16_t)0xD03Bu)
#define AM_CPU_OPCODE_ADD_W_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH ((uint16_t)0xD07Bu)

/*
 * ADD.L #imm,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the TENTH AND FINAL ADD addressing-mode mechanism -
 * Immediate, MC68000 mode 111 with register-field sub-selector `100`.
 * Mirrors MOVE's own R0057 establishment pattern. Establishes the
 * mechanism first (and, per real MC68000 hardware, ONLY - see below)
 * at `.L` size, read direction.
 *
 * Same MASK shape as R0083 (`0xF1FF`) - only the MATCH's own low 3
 * bits change to `100`. `AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH = 0xD0BC`
 * (from R0083's own `0xD0BB`, continuing the sub-mode-increments-by-1
 * arithmetic already confirmed across FOUR successive steps at both
 * the MOVE and ADD mnemonic boundaries, and independently re-confirmed
 * to continue at MOVE's own fifth step, `0x203B`->`0x203C`). Verified
 * via direct bit construction and cross-checked against the cached
 * Musashi opcode-table source (the general `add 32 er .` catch-all
 * row, allowed-ea legend `A+-DXWLdxI` - the uppercase `I` letter
 * confirms immediate as a legal source class; unlike every prior
 * mode-111 sub-form, there is no dedicated named Musashi row for
 * immediate at all, since the general catch-all row already covers
 * it).
 *
 * *** THE KEY NEW FACT, reused directly from MOVE's own R0057 finding
 * (itself verified there against Musashi's own C decode logic before
 * any code was written): immediate operands are NOT fetched via any
 * effective-address computation at all - the extension word(s)
 * themselves ARE the operand's own value, not an address to
 * dereference. This is the FIRST ADD addressing-mode handler with
 * only ONE fallible Memory operation total (the value read itself),
 * rather than the extension-word-read-then-effective-address-read
 * shape every prior ADD mode-111 sub-form has required.
 *
 * A single `am_memory_read32` call at `cpu->pc + 2` reads the full
 * 32-bit immediate value directly - reusing R0078's own already-
 * verified big-endian byte order, mirroring Absolute Long's own shape
 * exactly (though there the 32-bit value read was an ADDRESS to
 * dereference; here it directly IS the value).
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY CONSTRUCTION - for a
 * GENUINELY DIFFERENT REASON than either PC-relative mechanism
 * (R0081/R0083), reused directly from MOVE's own R0057 finding: an
 * immediate value has no address at all to write back to - the
 * concept of "ADD.L Dn,#imm" is not merely forbidden by hardware
 * convention (the way PC-relative destinations are), it is not even
 * semantically well-formed (there is nothing to be an lvalue).
 * Confirmed via Musashi's own opcode table: across every ADD
 * destination row, the destination spec-ea column NEVER contains `i`
 * - immediate is exclusively a source-side concept.
 *
 * PC advancement: pc += 6 (opcode word + two 16-bit immediate
 * extension words), identical to Absolute Long's own R0078
 * advancement amount, for an unrelated reason (there the two words
 * formed an address; here they form the value itself).
 *
 * A7 ALIASING: NOT APPLICABLE, for a genuinely THIRD distinct reason
 * in ADD's own history (after Absolute's "no register operand of any
 * kind" and PC-relative's "base is the program counter"): there is no
 * register operand of ANY role whatsoever, not even an index - the
 * extension words themselves ARE the value.
 *
 * ONE fallible Memory operation only (the 32-bit immediate read) - no
 * "effective address read failure" test category applies here, a
 * genuinely new test-suite shape distinct from every prior ADD
 * addressing mode's own two-plus-fallible-operation shape.
 *
 * No adjacency hazard, and ADD's own FIRST TEN-sibling non-collision
 * proof: re-confirmed against ADDA (different opmode) and ADD's own
 * plain-indirect/postincrement/predecrement/displacement/indexed/
 * absolute-short/absolute-long/pcdi/pcix/Dn,Dn rows (different
 * ea-mode, sub-mode, or opmode) - the final and largest non-collision
 * proof ADD's own addressing-mode surface will ever require.
 *
 * CCR: IDENTICAL formula to R0059's own plain-indirect finding.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 84th
 * consecutive Release, despite the genuinely new single-fallible-
 * operation handler shape. ADR-0005 is unaffected - `am_memory_read32`
 * is reused entirely unchanged; ADR-0005's own CPU-Memory interaction
 * contract never mandated a minimum operation count per handler.
 * ADR-0007 is unaffected - one more row, decoded exactly like every
 * other row. WITH THIS RELEASE, ADD's own addressing-mode coverage is
 * complete at `.L` size for ALL TEN mechanisms - only the byte/word
 * Immediate wave remains before ADD's own addressing-mode surface is
 * 100% closed. See
 * releases/R0085_CPU_Add_Immediate/specs/add_imm_dn_semantics.md.
 */
#define AM_CPU_OPCODE_ADD_L_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH ((uint16_t)0xD0BCu)

/*
 * ADD.B #imm,Dn / ADD.W #imm,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): R0085's own byte/word second wave for the (only)
 * read direction. Since Immediate addressing has no write direction
 * at all (confirmed R0085), completing this Release closes ADD's own
 * ENTIRE addressing-mode surface - all ten mechanisms, at every size
 * they support.
 *
 * Same MASK shape as R0085 (`0xF1FF`) - only the opmode field
 * substitution changes (byte=`000`, word=`001`, vs. `.L`'s own
 * `010`), applying the same `0x40`-per-opmode-step arithmetic already
 * confirmed at three prior structurally different ea-modes (plain
 * indirect R0061, Absolute Short R0077, Absolute Long R0080).
 * `AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH = 0xD03C`,
 * `AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH = 0xD07C` (both from R0085's own
 * `0xD0BC`, subtracting `0x80`/`0x40` respectively) - cross-checked
 * against MOVE's own byte/word Immediate finding (R0058), which uses
 * a structurally different top-nibble size field but the identical
 * low-order `0x03C`-shaped MATCH tail confirming sub-mode `100`.
 *
 * *** THE KEY FACT, re-verified fresh against MOVE's own R0058 doc
 * comment and Musashi's own `m68ki_read_imm_8` (not assumed to carry
 * over merely because both are Immediate mechanisms): a byte-sized
 * immediate is read as a FULL 16-bit extension word via
 * `am_memory_read16`, then masked to its own low 8 bits - NOT a
 * direct `am_memory_read8` call, since Immediate addressing has no
 * effective address at all and real MC68000 hardware always fetches
 * extension words at full 16-bit width, never as a standalone byte.
 * This is a genuine departure from every OTHER byte-sized ADD handler
 * in this project (R0060/R0064/R0067/R0070/R0073/R0076/R0079), all of
 * which call `am_memory_read8` directly at a computed effective
 * address - confirmed as the ONE genuinely new mechanism-specific
 * fact this byte-sized wave introduces, reusing MOVE's own R0058
 * finding directly per the "reuse across mnemonic boundary" pattern.
 *
 * The WORD form needs no such adjustment: `am_memory_read16` reads
 * the full 16-bit value directly, exactly as R0085's own `.L` form
 * reads its own 32-bit value directly.
 *
 * PC advancement: pc += 4 for BOTH sizes (opcode word + one 16-bit
 * immediate extension word) - re-confirmed fresh, not assumed from
 * R0085's own `.L`-size `pc += 6` (two extension words), matching
 * MOVE's own R0058 finding exactly.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as R0085 -
 * no register operand of any role whatsoever, re-confirmed at these
 * narrower sizes.
 *
 * ONE fallible Memory operation only, at each size - re-confirmed
 * fresh: the "effective address read failure" test category still
 * does not apply, since there is still no effective address at either
 * size.
 *
 * No adjacency hazard, and the project's FINAL non-collision proof
 * for ADD's own addressing-mode surface, against the byte/word-READ
 * sibling set: source-mode-111/register-100 is distinct from every
 * other mode-111 sub-form's own byte/word rows (Absolute Short R0077,
 * Absolute Long R0080, PC-relative Displacement R0082, PC-relative
 * Indexed R0084), every mode-2-through-6 byte/word row, and Dn,Dn/
 * ADDA - the last non-collision proof ADD's own addressing-mode
 * surface will ever require.
 *
 * CCR: identical shape to ADD.B/W (An),Dn (R0060): N/Z data-dependent
 * from the narrow result, V/C computed from the narrow-width overflow/
 * carry formula, X mirrors C.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5, despite the
 * genuinely new byte-read-width fact - the 85th consecutive Release
 * reaching this determination. Reading a 16-bit word and masking it
 * (rather than reading an 8-bit value directly) is instruction
 * semantics specific to how real MC68000 hardware fetches extension
 * words, not a new CPU-Memory interaction shape (ADR-0005, still just
 * `am_memory_read16`) or dispatch mechanism (ADR-0007, still one more
 * linearly-scanned row). WITH THIS RELEASE, ADD'S OWN ADDRESSING-MODE
 * SURFACE IS 100% COMPLETE - all ten mechanisms, every size each
 * supports. See
 * releases/R0086_CPU_Add_Immediate_Byte_Word/specs/add_imm_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADD_B_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH ((uint16_t)0xD03Cu)
#define AM_CPU_OPCODE_ADD_W_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH ((uint16_t)0xD07Cu)

/*
 * SUB.L Dn,Dn (Motorola MC68000 Family Programmer's Reference Manual):
 * same structural family as ADD.L above - top nibble 1001 instead of
 * 1101, opmode 010 (bits 8-6) selects "long size, Dn - <ea> -> Dn",
 * effective address fixed at mode 000 (Dn direct). Same tightest-
 * wildcard mask shape.
 *
 *   SUB.L Dn,Dn: 1001 DDD 010 000 SSS
 *
 * Verified: SUB.L D0,D1 = 0x9280 (0x9280 & 0xF1F8 == 0x9080).
 *
 * Same "no adjacency hazard" structural argument as ADD.L: SUBA.L
 * lives at opmode 111, a different value entirely, not reachable
 * through this match. Confirmed by a dedicated regression test in
 * tests/machine/test_cpu_sub.c. See
 * releases/R0011_CPU_Sub_Long/specs/sub_semantics.md.
 *
 * CCR formulas are genuinely different from ADD.L's, not a copy: C is
 * a plain unsigned comparison (a < b, no 64-bit widening needed for a
 * borrow the way addition's carry needs it); V's bit-trick omits the
 * "~" ADD.L's has ((a^b) & (a^result) & 0x80000000, vs ADD.L's
 * ~(a^b) & (a^result) & 0x80000000) - subtraction overflows on
 * different-sign operands, addition on same-sign operands. X is set
 * identically to C (borrow), same convention as ADD.L. An initial web
 * search claiming SUB does not affect X was checked and discarded -
 * that is CMP's behavior, not SUB's (see sub_semantics.md).
 * SUB.L Dn,Dn with reg_src == reg_dst always yields exactly zero -
 * unlike ADD.L's same-register case, which doubles the value.
 */
#define AM_CPU_OPCODE_SUB_L_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_L_DN_DN_MATCH ((uint16_t)0x9080u)

/*
 * SUB.B Dn,Dn, SUB.W Dn,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): same SUB encoding family as SUB.L above - only
 * the opmode field (bits 8-6) differs: 000=byte, 001=word (010=long,
 * already used by SUB_L). Both fix the effective-address field at
 * mode 000 (Dn direct), identical mask shape to SUB.L's.
 *
 *   SUB.B Dn,Dn: 1001 DDD 000 000 SSS
 *   SUB.W Dn,Dn: 1001 DDD 001 000 SSS
 *
 * Verified: SUB.B D0,D1 = 0x9200 (0x9200 & 0xF1F8 == 0x9000).
 * SUB.W D0,D1 = 0x9240 (0x9240 & 0xF1F8 == 0x9040).
 *
 * No adjacency hazard: SUBA has no byte form at all (address
 * registers cannot hold bytes); its word form lives at opmode 011,
 * not 000/001. See sub_semantics.md's opmode table (R0011).
 *
 * These exact opcodes (0x9000/0x9040, dst=src=D0) were R0011's own
 * "not yet implemented" misdecode-regression opcodes in
 * tests/machine/test_cpu_sub.c - now real, legal SUB.B D0,D0 / SUB.W
 * D0,D0 encodings. Since source==destination, the result is ALWAYS
 * exactly zero regardless of D0's value (the same fact SUB.L D3,D3
 * already established, R0011 - unlike ADD.B/W's same-register case,
 * which doubles the value, R0013). Those two tests are UPDATED (not
 * deleted) this Release, the same pattern R0013 used for ADD.B/W's
 * own analogous opcodes (itself modeled on tests/machine/test_cpu_swap.c's
 * R0007 update).
 *
 * Combines the same three previously-separate idioms R0013 combined
 * for ADD.B/W: two-sided partial-width read/write (MOVE.B/W, R0009),
 * widen-for-flags-only for N/Z (EXT.W, R0007), and real V/C/X
 * computation (SUB.L, R0011) - now at the narrower width itself, using
 * SUB.L's own borrow/overflow formulas (plain comparison for borrow,
 * no "~" in the overflow trick), not ADD's. See
 * releases/R0014_CPU_Sub_Byte_Word/specs/sub_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_B_DN_DN_MATCH ((uint16_t)0x9000u)
#define AM_CPU_OPCODE_SUB_W_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_W_DN_DN_MATCH ((uint16_t)0x9040u)

/*
 * SUB.L (An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the FIRST Release of the CPU Architecture milestone's own
 * NEXT MAJOR PHASE, opened immediately after ADD's own entire
 * addressing-mode surface reached 100% completion (R0086) - begins
 * SUB's own `<ea>` support, beyond its own current Dn,Dn-only state
 * (R0011/R0014). Deliberately scoped to `.L` size, read direction
 * only, mirroring ADD's own R0059 establishment pattern - itself
 * mirroring MOVE's own R0025 establishment pattern. Reuses MOVE's own
 * ENTIRE plain Address Register Indirect address-computation machinery
 * (`read_address_register` and `am_memory_read32`, byte-for-byte
 * unchanged - already independently re-confirmed reusable across a
 * mnemonic boundary once at ADD's own R0059) as the SOURCE operand,
 * then combines that fetched value with R0011's own already-proven
 * SUB.L Dn,Dn CCR formula (genuine borrow/overflow computation, X
 * mirroring C) unchanged - the destination register is BOTH the
 * second operand AND the result, exactly as the `Dn,Dn` form already
 * established.
 *
 * Same MASK shape as SUB.L Dn,Dn (`0xF1F8`) - the effective-address
 * MODE field (bits 5-3) was already fixed by that form's own mask
 * (fixed at `000`, Dn direct); this Release only changes WHAT it is
 * fixed AT (`010`, Address Register Indirect).
 * `AM_CPU_OPCODE_SUB_L_AI_DN_MATCH = 0x9090` (from `0x9080`, changing
 * only bits 5-3: `000` -> `010`) - the identical `+0x10` ea-mode step
 * ADD's own R0059 used deriving `0xD090` from `0xD080`. Verified via
 * direct bit construction and cross-checked against the cached
 * Musashi opcode-table source (`sub 32 er .`, bit pattern
 * `1001...010......`, allowed-ea legend `A+-DXWLdxI` - `A` confirms
 * Address Register Indirect as a legal source class for this exact
 * opmode; the opmode-to-direction assignment - `000`/`001`/`010` for
 * byte/word/long read direction, `100`/`101`/`110` for the write
 * direction - is IDENTICAL to ADD's own, re-confirmed via direct
 * inspection rather than assumed merely because both are arithmetic
 * mnemonics).
 *
 * No adjacency hazard: SUBA lives at opmode `011`/`111` (address-
 * register-sized forms), never at `010` - the same opmode-value
 * separation ADDA's own exclusion already relied on.
 *
 * PC advancement: pc += 2 (opcode word only) - Address Register
 * Indirect has no extension word at all, identical to ADD's own R0059
 * finding.
 *
 * A7 ALIASING: reuses `read_address_register`'s own already-proven
 * usp/ssp resolution unchanged, at a genuinely new call site (a SUB
 * instruction's own source-address role) - confirming this helper's
 * own design is truly mnemonic-agnostic across a SECOND mnemonic
 * boundary now (MOVE -> ADD at R0059, ADD -> SUB here).
 *
 * One fallible Memory operation (the effective-address read) -
 * identical shape to ADD.L (An),Dn's own R0059 finding.
 *
 * *** RE-VERIFIED, NOT ASSUMED, via direct inspection of the cached
 * Musashi source for SUB's own write-direction handler
 * (`M68KMAKE_OP(sub, 32, re, .)`): SUB's own write direction is
 * read-modify-write, `<ea> = <ea> - Dn` (`dst = m68ki_read_8(ea); res
 * = dst - src; m68ki_write_8(ea, res)`), matching ADD's own shape -
 * this confirms, rather than merely assumes by analogy, the write-
 * direction Release for this mechanism (whenever it is scheduled)
 * will need TWO fallible Memory operations at the same address (the
 * destination read, then the destination write) - no extension word
 * exists at this ea-mode, so this is NOT the three-operation shape
 * ADD's own indexed/displacement write-direction mechanisms need;
 * it is the SAME two-operation count ADD.L Dn,(An)'s own R0060
 * finding established for this identical ea-mode.
 *
 * CCR: IDENTICAL formula to SUB.L Dn,Dn (R0011) - re-confirmed, not
 * assumed, that genuine borrow/overflow computation is unaffected by
 * WHERE the source operand came from.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 86th
 * consecutive Release reaching this determination. ADR-0005 is
 * unaffected - the same `am_memory_read32` primitive, called exactly
 * as MOVE's own R0025 and ADD's own R0059 already call it. ADR-0007 is
 * unaffected - one more row, decoded exactly like every other row. A
 * NEW MNEMONIC combined with an ALREADY-PROVEN addressing mechanism is
 * a data-flow-level composition, not a new subsystem relationship or
 * dispatch shape - the same reasoning ADD's own R0059 already
 * established, now confirmed to hold across a SECOND mnemonic
 * boundary. See
 * releases/R0087_CPU_Sub_Address_Register_Indirect/specs/sub_ai_dn_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_L_AI_DN_MATCH ((uint16_t)0x9090u)

/*
 * SUB.L Dn,(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0087's own write-direction mirror - a genuine READ-
 * MODIFY-WRITE, `<ea> = <ea> - Dn`, matching ADD.L Dn,(An)'s own
 * R0060 shape. Directly confirmed (not assumed) via the cached
 * Musashi source at R0087's own Gate 0
 * (`M68KMAKE_OP(sub, 32, re, .)`: `dst = m68ki_read_32(ea); res = dst
 * - src; m68ki_write_32(ea, res)`).
 *
 * Same MASK shape (`0xF1F8`) as SUB.L (An),Dn - opmode `110` (bits
 * 8-6, the "re" / register-to-effective-address direction) and
 * ea-mode `010` (bits 5-3, Address Register Indirect) both fixed,
 * both register fields (DDD source, AAA destination-address) still
 * wildcarded. `AM_CPU_OPCODE_SUB_L_DN_AI_MATCH = 0x9190` (from
 * `0x9090`, the identical `+0x100` opmode step ADD's own R0060 used
 * deriving `0xD190` from `0xD090`). Verified via direct bit
 * construction and cross-checked against the cached Musashi opcode-
 * table source (`sub 32 re .`, bit pattern `1001...110......`,
 * allowed-ea legend `A+-DXWL...` - no lowercase `d`/`x`/`I`,
 * confirming PC-relative/immediate are NOT legal destinations,
 * consistent with every prior write-direction finding in this
 * project).
 *
 * TWO fallible Memory operations (the destination read, then the
 * destination write) at the SAME address - identical shape to ADD.L
 * Dn,(An)'s own R0060 finding for this same ea-mode (corrected
 * fresh at this Release from an earlier draft's own erroneous "three
 * operations" claim, caught by re-reading `handle_add_l_dn_ai`'s own
 * actual implementation before writing any R0088 code - no extension
 * word exists at plain Address Register Indirect, so the three-
 * operation count only applies to ADD's own indexed/displacement
 * write mechanisms, never to this one).
 *
 * PC advancement: pc += 2 (opcode word only), identical to every
 * plain-indirect ADD/SUB handler so far.
 *
 * A7 aliasing: reuses `read_address_register` unchanged for the
 * destination address, identical role to R0087's own source-address
 * usage.
 *
 * No adjacency hazard: re-confirmed against SUBA (opmode `111`, an
 * entirely different opmode value) and against R0087's own `<ea>,Dn`
 * row (opmode `010`) - the OPMODE field alone disambiguates every
 * SUB-family row, the same discipline ADD's own R0060 established.
 *
 * CCR: the IDENTICAL formula to SUB.L Dn,Dn (R0011) / SUB.L (An),Dn
 * (R0087) - re-confirmed that genuine borrow/overflow computation is
 * unaffected by which operand is register-sourced and which is
 * Memory-sourced; only the input roles differ (here, Dn is the
 * subtrahend `src`, the Memory read is `dst`).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 87th
 * consecutive Release. ADR-0005 is unaffected - still just
 * `am_memory_read32`/`am_memory_write32`. ADR-0007 is unaffected -
 * one more row. WITH THIS RELEASE, SUB's own plain Address Register
 * Indirect mechanism is 100% COMPLETE at `.L` size, both directions -
 * the FIRST of SUB's own ten mechanisms to reach that state,
 * mirroring ADD's own R0059+R0060 milestone. See
 * releases/R0088_CPU_Sub_Address_Register_Indirect_Write/specs/sub_dn_ai_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_L_DN_AI_MATCH ((uint16_t)0x9190u)

/*
 * SUB.B (An),Dn / SUB.W (An),Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): R0087's own byte/word second wave for the read
 * direction, mirroring ADD's own R0061 pattern for this identical
 * ea-mode. Same MASK shape (`0xF1F8`) - only the opmode field's own
 * top nibble changes: `000`=byte, `001`=word (vs `010`=long, R0087).
 * `AM_CPU_OPCODE_SUB_B_AI_DN_MATCH = 0x9010`,
 * `AM_CPU_OPCODE_SUB_W_AI_DN_MATCH = 0x9050`. Verified via direct bit
 * construction and cross-checked against the cached Musashi opcode-
 * table source (`sub 8 er .` / `sub 16 er .`, bit patterns
 * `1001...000......` / `1001...001......`).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic
 * (`M68KMAKE_OP(sub, 8, er, .)` / `sub, 16, er, .`) that the fetched
 * value is read via a genuine narrow read (`M68KMAKE_GET_OPER_AY_8`/
 * `_16`, resolving to a direct byte/word Memory read at the effective
 * address) - NOT a wider read masked down.
 *
 * CCR: SUB.B/W Dn,Dn's own R0014 formula (computed AT the narrower
 * width) reused unchanged, with the second operand now Memory-sourced
 * instead of register-sourced - re-confirmed via a full four-quadrant
 * boundary matrix per size, not assumed to transfer from R0087's own
 * `.L`-size finding.
 *
 * PC advancement: pc += 2 (opcode word only), identical to R0087.
 *
 * One fallible Memory operation per size (the source read) - identical
 * shape to R0087's own `.L` finding.
 *
 * No adjacency hazard: SUBA has no byte form at all; its word form
 * lives at opmode `011`, distinct from this Release's own `000`/`001`.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 88th
 * consecutive Release. See
 * releases/R0089_CPU_Sub_Address_Register_Indirect_Byte_Word/specs/sub_ai_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_B_AI_DN_MATCH ((uint16_t)0x9010u)
#define AM_CPU_OPCODE_SUB_W_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_W_AI_DN_MATCH ((uint16_t)0x9050u)

/*
 * SUB.B Dn,(An) / SUB.W Dn,(An) (Motorola MC68000 Family Programmer's
 * Reference Manual): R0088's own byte/word second wave for the write
 * (read-modify-write) direction, mirroring ADD's own R0062 pattern for
 * this identical ea-mode. Closes SUB's own plain Address Register
 * Indirect matrix completely - all three sizes, both directions - the
 * FIRST of SUB's own ten mechanisms to reach that state, mirroring
 * ADD's own R0059-R0062 milestone.
 *
 * Same MASK shape (`0xF1F8`) - only the opmode field's own top nibble
 * changes: `100`=byte, `101`=word (vs `110`=long, R0088).
 * `AM_CPU_OPCODE_SUB_B_DN_AI_MATCH = 0x9110`,
 * `AM_CPU_OPCODE_SUB_W_DN_AI_MATCH = 0x9150`. Verified via direct bit
 * construction and cross-checked against the cached Musashi opcode-
 * table source (`sub 8 re .` / `sub 16 re .`, bit patterns
 * `1001...100......` / `1001...101......`, allowed-ea legend
 * `A+-DXWL...` - no lowercase `d`/`x`/`I`, confirming PC-relative/
 * immediate are NOT legal destinations at these sizes either).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic
 * (`M68KMAKE_OP(sub, 8, re, .)` / `sub, 16, re, .`) that BOTH forms are
 * genuine READ-MODIFY-WRITE at their own narrow width - a direct
 * `m68ki_read_8`/`write_8` (or `_16`) pair at the effective address,
 * NOT a wider 32-bit read/write masked down. This confirms R0088's own
 * `<ea> = <ea> - Dn` finding holds unchanged at narrower widths.
 *
 * CCR: SUB.B/W Dn,Dn's own R0014 formula (computed AT the narrower
 * width) reused unchanged, with the Memory-read value now playing the
 * `dst` role (the opposite role from R0089's own `<ea>,Dn` direction)
 * - re-confirmed via a full four-quadrant boundary matrix per size.
 *
 * TWO fallible Memory operations per size (destination read, then
 * destination write) at the SAME address - identical shape to R0088's
 * own finding for this ea-mode, re-verified fresh (not copied
 * blindly) per the R0087->R0088 documentation-correction lesson:
 * always re-read the actual cited handler's own implementation before
 * stating an operation count.
 *
 * PC advancement: pc += 2 (opcode word only), identical to every
 * plain-indirect SUB handler so far.
 *
 * No adjacency hazard: SUBA has no byte form at all; its word form
 * lives at opmode `011`, distinct from this Release's own `100`/`101`.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 89th
 * consecutive Release. WITH THIS RELEASE, SUB's own plain Address
 * Register Indirect mechanism is 100% COMPLETE - all three sizes, both
 * directions. See
 * releases/R0090_CPU_Sub_Address_Register_Indirect_Write_Byte_Word/specs/sub_dn_ai_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_B_DN_AI_MATCH ((uint16_t)0x9110u)
#define AM_CPU_OPCODE_SUB_W_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_W_DN_AI_MATCH ((uint16_t)0x9150u)

/*
 * SUB.L (An)+,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the SECOND of SUB's own ten addressing-mode mechanisms,
 * mirroring ADD's own R0063 establishment pattern (itself mirroring
 * MOVE's own R0029). Deliberately scoped to `.L` size, read direction
 * only. Reuses MOVE's own `read_address_register`/
 * `write_address_register` pair completely unchanged: the value is
 * read from the CURRENT address, THEN (only on a successful read) the
 * address register is incremented by 4 - the identical ordering
 * `handle_add_l_pi_dn` (R0063) already established, now confirmed to
 * hold across a SECOND mnemonic boundary (MOVE->ADD at R0063,
 * ADD->SUB here).
 *
 * Same MASK shape (`0xF1F8`) as every SUB row so far - only the
 * effective-address MODE field changes, from `010` (plain indirect,
 * R0087) to `011` (postincrement). `AM_CPU_OPCODE_SUB_L_PI_DN_MATCH =
 * 0x9098` (from `0x9090`, changing bits 5-3: `010` -> `011`, the
 * identical `+0x08` step ADD's own R0063 already used deriving
 * `0xD098` from `0xD090`). Verified via direct bit construction and
 * cross-checked against the cached Musashi opcode-table source (the
 * general `sub 32 er .` catch-all, allowed-ea legend `A+-DXWLdxI` -
 * the `+` letter confirms postincrement as a legal source class).
 *
 * CCR: IDENTICAL formula to R0087's own plain-indirect finding -
 * re-confirmed, not assumed, that fetching from the PRE-increment
 * address changes nothing about how the fetched value composes with
 * SUB's own borrow/overflow computation.
 *
 * A7 byte-size exception: NOT YET RELEVANT at `.L` size (MOVE's own
 * R0031 finding only applies to a byte-sized postincrement wave) -
 * deferred explicitly to SUB's own eventual byte/word postincrement
 * Release, to be re-confirmed there rather than assumed.
 *
 * PC advancement: pc += 2 (opcode word only), identical to plain
 * indirect - postincrement has no extension word either.
 *
 * One fallible Memory operation (the source read) - if it fails, the
 * address register is NOT incremented, identical to ADD's own R0063
 * finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/Dn,Dn rows (different ea-mode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 90th
 * consecutive Release. See
 * releases/R0091_CPU_Sub_Postincrement/specs/sub_pi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_L_PI_DN_MATCH ((uint16_t)0x9098u)

/*
 * SUB.B (An)+,Dn / SUB.W (An)+,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0091's own byte/word second wave
 * for the READ direction, mirroring ADD's own R0065 establishment
 * pattern (itself mirroring MOVE's own R0031 establishment pattern
 * for the A7 exception).
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0091), ea-mode stays `011`
 * (postincrement). `AM_CPU_OPCODE_SUB_B_PI_DN_MATCH = 0x9018` (from
 * R0089's own `0x9010`, the identical `+0x08` ea-mode step R0091
 * already used deriving `0x9098` from `0x9090`).
 * `AM_CPU_OPCODE_SUB_W_PI_DN_MATCH = 0x9058` (from R0089's own
 * `0x9050`, same `+0x08` step). Verified via direct bit construction
 * and cross-checked against the cached Musashi opcode-table source
 * (the general `sub 8/16 er .` catch-all rows, allowed-ea legend
 * `A+-DXWLdxI` - the `+` letter confirms postincrement as a legal
 * source class at these sizes too).
 *
 * *** THE A7 BYTE-SIZE POSTINCREMENT EXCEPTION, RE-CONFIRMED FOR SUB
 * FOR THE FIRST TIME ***: MOVE's own R0031 established that a byte-
 * sized postincrement of A7 specifically advances by 2, not 1 (real
 * MC68000 hardware keeps the stack pointer word-aligned). This was
 * explicitly deferred (not assumed) at R0091's own `.L`-size Gate 0.
 * Re-derived fresh here: the SAME exception applies to SUB.B (An)+,Dn,
 * for the SAME hardware reason (An is aliased to the SAME physical A7
 * whether the opcode is MOVE, ADD, or SUB) - reuses
 * `postincrement_byte_amount` (R0031, file-local to am_cpu.c)
 * completely unchanged, now confirmed reusable across a THIRD
 * mnemonic boundary. WORD size needs no equivalent handling - the
 * increment (2) is already even for every register.
 *
 * Re-confirmed, not assumed, via the cached Musashi source that the
 * fetched value is a genuine narrow read (`M68KMAKE_GET_OPER_AY_8`/
 * `_16` at the effective address), NOT a wider read masked down -
 * mirroring R0089's own byte/word finding for plain indirect exactly.
 *
 * CCR: SUB.B/W Dn,Dn's own R0014 formula reused unchanged, re-
 * confirmed via a four-quadrant boundary matrix per size, with the
 * second operand Memory-sourced from the pre-increment address.
 *
 * PC advancement: pc += 2 (opcode word only) - postincrement has no
 * extension word at any size.
 *
 * One fallible Memory operation per size (the source read); on
 * failure, the address register is NOT incremented - identical shape
 * to R0091's own `.L`-size finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect-byte/word/postincrement-long/Dn,Dn rows
 * (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 91st
 * consecutive Release. See
 * releases/R0092_CPU_Sub_Postincrement_Byte_Word/specs/sub_pi_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_B_PI_DN_MATCH ((uint16_t)0x9018u)
#define AM_CPU_OPCODE_SUB_W_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_W_PI_DN_MATCH ((uint16_t)0x9058u)

/*
 * SUB.L Dn,(An)+ (Motorola MC68000 Family Programmer's Reference
 * Manual): R0091's own write-direction mirror - a read-modify-write
 * (like R0088's own plain-indirect finding) PLUS a postincrement side
 * effect, mirroring ADD's own R0064 establishment pattern. Same MASK
 * shape (`0xF1F8`), opmode `110` (long, `Dn,<ea>`, same as R0088)
 * combined with ea-mode `011` (postincrement, same as R0091).
 * `AM_CPU_OPCODE_SUB_L_DN_PI_MATCH = 0x9198` (from R0088's own
 * `0x9190`, the identical `+0x08` ea-mode step R0091 already used
 * deriving `0x9098` from `0x9090`). Verified via direct bit
 * construction and cross-checked against the cached Musashi opcode-
 * table source (the general `sub 32 re .` catch-all, allowed-ea
 * legend `A+-DXWL...` - the `+` letter confirms postincrement as a
 * legal destination class too).
 *
 * ORDERING, per this project's own established convention (reused
 * unchanged from ADD's own R0064 finding, not re-derived): the
 * read-modify-write happens at the address register's OWN CURRENT
 * value - the SAME address for both the internal read and the final
 * write, exactly as R0088's own plain-indirect handler already does -
 * and the address register is incremented by 4 ONLY AFTER the WRITE
 * (the LAST of the two Memory operations) succeeds. This extends the
 * "cpu completely untouched on any failure" invariant to the address
 * register too.
 *
 * THREE distinct outcomes, each with its own dedicated test: (a) the
 * destination READ fails - cpu and address register both untouched;
 * (b) the destination WRITE fails (read already succeeded) - cpu
 * (including Dn, pure source) and address register both STILL
 * untouched; (c) success - Dn unchanged, Memory holds the difference,
 * the address register is incremented by 4.
 *
 * CCR: identical formula to R0088's own finding, unaffected by the
 * pending increment - re-confirmed via a four-quadrant matrix.
 *
 * PC advancement: pc += 2 (opcode word only) - postincrement has no
 * extension word either.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement-read/Dn,Dn rows
 * (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 92nd
 * consecutive Release. `write_address_register` (R0029/R0091) is
 * reused unchanged, now combined with a read-modify-write for SUB
 * for the first time - a data-flow-level composition of two already-
 * proven mechanisms (R0088's own read-modify-write shape, R0091's own
 * postincrement-on-success ordering), not a new subsystem
 * relationship or dispatch shape. See
 * releases/R0093_CPU_Sub_Postincrement_Write/specs/sub_dn_pi_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_L_DN_PI_MATCH ((uint16_t)0x9198u)

/*
 * SUB.B Dn,(An)+ / SUB.W Dn,(An)+ (Motorola MC68000 Family
 * Programmer's Reference Manual): R0093's own byte/word second wave
 * for the WRITE (read-modify-write-plus-postincrement) direction,
 * mirroring ADD's own R0065 write-direction half, and MOVE's own
 * R0031/R0032 establishment pattern for the A7 exception on the
 * postincrement side effect. WITH THIS PAIR, SUB's own Postincrement
 * mechanism is 100% COMPLETE at all three sizes, both directions -
 * the SECOND SUB addressing-mode mechanism (after plain Address
 * Register Indirect) to reach that state.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0093), ea-mode stays `011`
 * (postincrement). `AM_CPU_OPCODE_SUB_B_DN_PI_MATCH = 0x9118` (from
 * R0090's own `0x9110`, the identical `+0x08` ea-mode step R0093
 * already used deriving `0x9198` from `0x9190`).
 * `AM_CPU_OPCODE_SUB_W_DN_PI_MATCH = 0x9158` (from R0090's own
 * `0x9150`, same `+0x08` step). Verified via direct bit construction
 * and cross-checked against the cached Musashi opcode-table source
 * (the general `sub 8/16 re .` catch-all rows, allowed-ea legend
 * `A+-DXWL...` - the `+` letter confirms postincrement as a legal
 * destination class too).
 *
 * Re-confirmed, not assumed, via the cached Musashi source that both
 * forms are genuine READ-MODIFY-WRITE at their own narrow width - a
 * direct byte/word Memory read/write pair at the effective address,
 * NOT a wider 32-bit read/write masked down - mirroring R0090's own
 * byte/word finding for plain indirect write exactly.
 *
 * ORDERING, unchanged from R0093's own `.L`-size finding: the
 * read-modify-write happens at the address register's OWN CURRENT
 * value, and the address register is incremented ONLY AFTER the WRITE
 * (the LAST of the two Memory operations) succeeds.
 *
 * *** THE A7 BYTE-SIZE POSTINCREMENT EXCEPTION, RE-CONFIRMED FOR SUB's
 * OWN WRITE DIRECTION ***: `SUB.B Dn,(An)+` with An=A7 advances A7 by
 * 2, not 1, the SAME hardware reason and the SAME
 * `postincrement_byte_amount` helper (R0031) reused unchanged - now
 * confirmed relevant to a read-modify-write handler for SUB, mirroring
 * ADD's own R0065 finding. WORD size needs no equivalent handling.
 *
 * THREE distinct outcomes per size, each with its own dedicated test,
 * mirroring R0093's own `.L`-size set: (a) the destination READ fails
 * - cpu and address register both untouched; (b) the destination
 * WRITE fails (read already succeeded) - cpu (including Dn, pure
 * source) and address register both STILL untouched; (c) success - Dn
 * unchanged, Memory holds the difference, the address register is
 * incremented by the correct (A7-aware) amount.
 *
 * CCR: SUB.B/W Dn,Dn's own R0014 formula reused unchanged, re-
 * confirmed via a four-quadrant boundary matrix per size, unaffected
 * by the pending increment.
 *
 * PC advancement: pc += 2 (opcode word only) - postincrement has no
 * extension word at any size.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect-byte/word-write/postincrement-long-
 * write/Dn,Dn rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 93rd
 * consecutive Release. See
 * releases/R0094_CPU_Sub_Postincrement_Write_Byte_Word/specs/sub_dn_pi_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_B_DN_PI_MATCH ((uint16_t)0x9118u)
#define AM_CPU_OPCODE_SUB_W_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_W_DN_PI_MATCH ((uint16_t)0x9158u)

/*
 * SUB.L -(An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the THIRD of SUB's own ten addressing-mode mechanisms -
 * Predecrement, mirroring ADD's own R0066 establishment pattern
 * (itself mirroring MOVE's own R0033). Deliberately scoped to `.L`
 * only, read direction only.
 *
 * Same MASK shape (`0xF1F8`) as every SUB row so far - only the
 * effective-address MODE field changes, from `010` (plain indirect,
 * R0087) to `100` (predecrement), a `+0x10` step (mode_value*8: mode
 * 4 minus mode 2, times 8). `AM_CPU_OPCODE_SUB_L_PD_DN_MATCH = 0x90A0`
 * (from `0x9090`). Verified via direct bit construction and cross-
 * checked against the cached Musashi opcode-table source (the general
 * `sub 32 er .` catch-all, allowed-ea legend `A+-DXWLdxI` - the `-`
 * letter confirms predecrement as a legal source class).
 *
 * DECREMENT-BEFORE-ACCESS, reused unchanged from ADD's own R0066
 * finding (itself reused from MOVE's own R0033): the effective address
 * is computed by subtracting 4 from An FIRST, then that NEW
 * (already-decremented) value is used as the address for the actual
 * Memory access - the opposite order from postincrement. Re-confirmed
 * fresh via a dedicated test using DISTINCT values at the ORIGINAL and
 * NEW (decremented) addresses.
 *
 * FAILURE INVARIANT: the new (decremented) address is computed into a
 * LOCAL variable first, but `write_address_register` is only called
 * AFTER the Memory read succeeds - so on a FAILED read, the address
 * register is NOT decremented, the same "cpu completely untouched on
 * any failure" invariant postincrement already follows.
 *
 * CCR: IDENTICAL formula to R0087's own plain-indirect finding.
 *
 * A7 byte-size PREdecrement exception: NOT YET RELEVANT at `.L` size
 * (MOVE's own R0035 finding only applies to a byte-sized predecrement
 * wave) - deferred explicitly to SUB's own eventual byte/word
 * predecrement Release.
 *
 * PC advancement: pc += 2 (opcode word only) - predecrement has no
 * extension word either.
 *
 * One fallible Memory operation (the source read) - if it fails, the
 * address register is NOT decremented.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/Dn,Dn rows (different
 * ea-mode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 94th
 * consecutive Release. See
 * releases/R0095_CPU_Sub_Predecrement/specs/sub_pd_dn_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_L_PD_DN_MATCH ((uint16_t)0x90A0u)

/*
 * SUB.L Dn,-(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0095's own write-direction mirror - a read-modify-write
 * (like R0088's own plain-indirect finding) combined with the
 * decrement-before-access ordering, mirroring ADD's own R0067
 * establishment pattern. Same MASK shape (`0xF1F8`), opmode `110`
 * (long, `Dn,<ea>`, same as R0088) combined with ea-mode `100`
 * (predecrement, same as R0095). `AM_CPU_OPCODE_SUB_L_DN_PD_MATCH =
 * 0x91A0` (from `0x90A0`, the identical `+0x100` opmode step R0088
 * already used deriving `0x9190` from `0x9090`).
 *
 * ORDERING: the new (decremented) address is computed FIRST (into a
 * local variable), the read-modify-write happens AT that new address,
 * and `write_address_register` is only called AFTER the write
 * succeeds - so on any failure the address register is untouched,
 * reused unchanged from ADD's own R0067 finding.
 *
 * CCR: identical formula to R0088's own finding.
 *
 * A7 byte-size PREdecrement exception: NOT YET RELEVANT at `.L` size,
 * deferred to SUB's own eventual byte/word predecrement write wave.
 *
 * PC advancement: pc += 2 (opcode word only) - predecrement has no
 * extension word either.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement-read/Dn,Dn
 * rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 95th
 * consecutive Release. See
 * releases/R0096_CPU_Sub_Predecrement_Write/specs/sub_dn_pd_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_L_DN_PD_MATCH ((uint16_t)0x91A0u)

/*
 * SUB.B -(An),Dn / SUB.W -(An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0095's own byte/word second wave
 * for the READ direction, mirroring R0092's own analogous byte/word
 * wave for postincrement and ADD's own R0068 establishment pattern
 * (itself mirroring MOVE's own R0035 for the A7 PREdecrement
 * exception).
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0095), ea-mode stays `100`
 * (predecrement). `AM_CPU_OPCODE_SUB_B_PD_DN_MATCH = 0x9020` (from
 * R0089's own `0x9010`, the identical `+0x10` ea-mode step R0095
 * already used deriving `0x90A0` from `0x9090`).
 * `AM_CPU_OPCODE_SUB_W_PD_DN_MATCH = 0x9060` (from R0089's own
 * `0x9050`, same `+0x10` step). Verified via direct bit construction
 * and cross-checked against the cached Musashi opcode-table source
 * (the general `sub 8/16 er .` catch-all rows, allowed-ea legend
 * `A+-DXWLdxI` - the `-` letter confirms predecrement as a legal
 * source class at these sizes too).
 *
 * *** THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, RE-CONFIRMED FOR SUB
 * FOR THE FIRST TIME (R0095/R0096 were `.L`-only, where the exception
 * is not observable) ***: MOVE's own R0035 established that a byte-
 * sized predecrement of A7 specifically decrements by 2, not 1 (real
 * MC68000 hardware keeps the stack pointer word-aligned) - already
 * confirmed to transfer to ADD at R0068. Re-derived fresh here: the
 * SAME exception applies to `SUB.B -(An),Dn`, for the SAME hardware
 * reason (An is aliased to the SAME physical A7 whether the opcode is
 * MOVE, ADD, or SUB) - reuses `predecrement_byte_amount` (R0035,
 * file-local to `am_cpu.c`) completely unchanged. WORD size needs no
 * equivalent handling - the decrement (2) is already even for every
 * register.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down - mirroring R0089's
 * own byte/word finding for plain indirect exactly.
 *
 * CCR: R0014's own SUB.B/W formula reused unchanged, re-confirmed via
 * a four-quadrant boundary matrix per size, with the second operand
 * Memory-sourced from the new (decremented) address.
 *
 * PC advancement: pc += 2 (opcode word only) - predecrement has no
 * extension word at any size.
 *
 * One fallible Memory operation per size (the source read); on
 * failure, the address register is NOT decremented - identical shape
 * to R0095's own `.L`-size finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect-byte/word/postincrement-byte/word/
 * predecrement-long-both-directions/Dn,Dn rows (different ea-mode or
 * opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 96th
 * consecutive Release. See
 * releases/R0097_CPU_Sub_Predecrement_Byte_Word/specs/sub_pd_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_B_PD_DN_MATCH ((uint16_t)0x9020u)
#define AM_CPU_OPCODE_SUB_W_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_W_PD_DN_MATCH ((uint16_t)0x9060u)

/*
 * SUB.B Dn,-(An) / SUB.W Dn,-(An) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0097's own byte/word second wave
 * for the WRITE (read-modify-write-plus-decrement) direction, closing
 * SUB's own Predecrement mechanism entirely - the THIRD SUB
 * addressing-mode mechanism to reach full completion, mirroring ADD's
 * own R0068 write-direction counterpart and R0096's own `.L`-size
 * write-direction finding.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0096), ea-mode stays `100`
 * (predecrement). `AM_CPU_OPCODE_SUB_B_DN_PD_MATCH = 0x9120` (from
 * R0097's own `0x9020`, the established `+0x100` opmode step R0096
 * already used deriving `0x91A0` from `0x90A0`).
 * `AM_CPU_OPCODE_SUB_W_DN_PD_MATCH = 0x9160` (from R0097's own
 * `0x9060`, same `+0x100` step). Verified via direct bit construction
 * and cross-checked against the cached Musashi opcode-table source
 * (the general `sub 8/16 re .` catch-all rows, allowed-ea legend
 * `A+-DXWL` - the `-` letter confirms predecrement as a legal
 * destination class at these sizes too).
 *
 * READ-MODIFY-WRITE at narrow width, re-confirmed fresh via Musashi's
 * own `M68KMAKE_OP(sub, 8/16, ., pd)` - combines R0096's own `.L`-size
 * write-direction ordering (the new decremented address is computed
 * FIRST into a local variable, the read-modify-write happens AT that
 * address, and `write_address_register` is only called AFTER the
 * write succeeds) with R0090's own byte/word write-direction finding
 * for plain indirect (a genuine narrow `m68ki_read_8`/`_16` and
 * `m68ki_write_8`/`_16` pair, NOT a wider read/write masked down).
 *
 * *** THE A7 BYTE-SIZE PREDECREMENT EXCEPTION, RE-CONFIRMED FOR THE
 * WRITE DIRECTION FOR THE FIRST TIME (previously only confirmed for
 * SUB's own READ direction at R0097) ***: `SUB.B Dn,-(A7)` decrements
 * A7 by 2, not 1, reusing `predecrement_byte_amount` (R0035) unchanged
 * - mirrors R0094's own postincrement write-direction re-confirmation
 * exactly. WORD size needs no equivalent handling.
 *
 * CCR: R0014's own SUB.B/W formula reused unchanged, with the
 * Memory-read value playing the `dst` role (`result = dst - src`),
 * re-confirmed via a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 2 (opcode word only) - predecrement has no
 * extension word at any size.
 *
 * TWO fallible Memory operations per size (destination read,
 * destination write); on either failure, the address register is NOT
 * decremented - identical shape to R0096's own `.L`-size finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement-read/
 * predecrement-long-both-directions/Dn,Dn rows (different ea-mode or
 * opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 97th
 * consecutive Release. See
 * releases/R0098_CPU_Sub_Predecrement_Write_Byte_Word/specs/sub_dn_pd_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_B_DN_PD_MATCH ((uint16_t)0x9120u)
#define AM_CPU_OPCODE_SUB_W_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_W_DN_PD_MATCH ((uint16_t)0x9160u)

/*
 * SUB.L (d16,An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the FOURTH of SUB's own ten addressing-mode mechanisms -
 * Displacement, mirroring ADD's own R0069 establishment pattern
 * (itself mirroring MOVE's own R0037). Deliberately scoped to `.L`
 * only, read direction only, mirroring R0087's/R0091's/R0095's own
 * "long first, new mechanism in isolation" pattern.
 *
 * *** THE FIRST SUB MECHANISM WITH AN EXTENSION WORD ***: every SUB
 * mechanism so far (plain indirect, postincrement, predecrement) has
 * had NO extension word. Displacement introduces a 16-bit signed
 * extension word (the displacement itself) fetched at `pc+2`,
 * immediately following the opcode word - the first time `pc`
 * advances by 4 instead of 2 for any SUB Release.
 *
 * Same MASK shape (`0xF1F8`) as every SUB row so far - only the
 * effective-address MODE field changes, from `010` (plain indirect,
 * R0087) to `101` (displacement). `AM_CPU_OPCODE_SUB_L_DI_DN_MATCH =
 * 0x90A8` (from `0x9090`, the identical `+0x18` ea-mode step ADD's own
 * R0069 used deriving `0xD0A8` from `0xD090`). Verified via direct bit
 * construction and cross-checked against the cached Musashi
 * opcode-table row (the general `sub 32 er .` catch-all, allowed-ea
 * legend `A+-DXWLdxI` - the `D` letter confirms `(d16,An)` as a legal
 * source class, no dedicated named row needed).
 *
 * EFFECTIVE ADDRESS: reused UNCHANGED from MOVE's own R0037/ADD's own
 * R0069 formula - `read_address_register(cpu, reg_an) +
 * sign_extend(displacement)`, where the displacement is fetched via
 * `am_memory_read16` at `cpu->pc + 2` BEFORE the base is read (the
 * extension-word read is attempted first so its own failure is
 * detected before any other work).
 *
 * TWO fallible Memory operations (the extension-word read AND the
 * effective-address read) - a genuinely new failure shape for SUB: on
 * EITHER failure, `cpu` is left completely unmodified and `pc` is NOT
 * advanced, even if the extension word was already read successfully.
 * Mirrors ADD's own R0069/MOVE's own R0037 finding exactly.
 *
 * CCR: IDENTICAL formula to R0087's own plain-indirect finding -
 * re-confirmed, not assumed, that an extension-word-derived effective
 * address changes nothing about how the fetched value composes with
 * SUB's own borrow/overflow computation.
 *
 * No A7 exception: Displacement addressing has NO auto-modify side
 * effect at all - neither the postincrement (R0094) nor the
 * predecrement (R0098) A7 exception applies here, confirmed explicitly
 * rather than silently omitted.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word) - the FIRST SUB mechanism to advance by more than 2.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/Dn,Dn rows
 * (different ea-mode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 98th
 * consecutive Release. `read_address_register` (R0025) is reused
 * unchanged; the extension-word-plus-effective-address computation
 * shape is reused unchanged from MOVE's own R0037/ADD's own R0069 - a
 * data-flow-level composition of already-proven pieces, not a new
 * subsystem relationship or dispatch shape. See
 * releases/R0099_CPU_Sub_Displacement/specs/sub_di_dn_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_L_DI_DN_MATCH ((uint16_t)0x90A8u)

/*
 * SUB.L Dn,(d16,An) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0099's own write-direction mirror - a read-modify-write
 * (like R0088's own plain-indirect finding) PLUS the extension-word
 * fetch R0099 already established. Same MASK shape (`0xF1F8`), opmode
 * `110` (long, `Dn,<ea>`, same as R0088) combined with ea-mode `101`
 * (displacement, same as R0099). `AM_CPU_OPCODE_SUB_L_DN_DI_MATCH =
 * 0x91A8` (from R0088's own `0x9190`, the identical `+0x18` ea-mode
 * step R0099 already used deriving `0x90A8` from `0x9090`). Verified
 * via direct bit construction and cross-checked against the cached
 * Musashi opcode-table row (the general `sub 32 re .` catch-all,
 * allowed-ea legend `A+-DXWL...` - the `D` letter confirms
 * `(d16,An)` as a legal destination class too).
 *
 * *** THREE FALLIBLE MEMORY OPERATIONS - A GENUINELY NEW COUNT FOR
 * SUB ***: the extension-word read (attempted FIRST, at `pc+2`), then
 * the destination read (at the extension-word-derived effective
 * address), then the destination write (at that SAME address). On ANY
 * of the three failing, `cpu` is left completely unmodified and `pc`
 * is NOT advanced - nothing commits until ALL THREE succeed. In this
 * project's own flat Memory model, the destination read and write
 * share one bounds check at one address, so (mirroring R0088's/R0093's/
 * R0096's own equivalent finding) a genuinely separate "read succeeds,
 * write fails" scenario does not exist - only the extension-word-read
 * failure and the destination-read failure are independently
 * reachable.
 *
 * CCR: identical formula to R0088's own finding, unaffected by the
 * extension-word-derived address - re-confirmed via a four-quadrant
 * matrix.
 *
 * No A7 exception: Displacement addressing has no auto-modify side
 * effect in either direction.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word), identical to R0099's own read-direction finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement-read/Dn,Dn rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 99th
 * consecutive Release. `read_address_register` (R0025) is reused
 * unchanged, now combined with a read-modify-write AND an extension-
 * word fetch for the first time in SUB's own history - a data-flow-
 * level composition of two already-proven mechanisms (R0088's own
 * read-modify-write shape, R0099's own extension-word-first ordering),
 * not a new subsystem relationship or dispatch shape. See
 * releases/R0100_CPU_Sub_Displacement_Write/specs/sub_dn_di_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_L_DN_DI_MATCH ((uint16_t)0x91A8u)

/*
 * SUB.B (d16,An),Dn / SUB.W (d16,An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0099's own byte/word second wave
 * for the READ direction, mirroring ADD's own R0071 establishment
 * pattern.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0099), ea-mode stays `101`
 * (displacement). `AM_CPU_OPCODE_SUB_B_DI_DN_MATCH = 0x9028` (from
 * R0089's own `0x9010`, the identical `+0x18` ea-mode step R0099
 * already used deriving `0x90A8` from `0x9090`).
 * `AM_CPU_OPCODE_SUB_W_DI_DN_MATCH = 0x9068` (from R0089's own
 * `0x9050`, same `+0x18` step). Verified via direct bit construction
 * and cross-checked against the cached Musashi opcode-table source
 * (the general `sub 8/16 er .` catch-all rows, allowed-ea legend
 * `A+-DXWLdxI` - the `D` letter confirms `(d16,An)` as a legal source
 * class at these sizes too).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * extension-word-derived effective address), NOT a wider read masked
 * down - mirroring R0089's own byte/word finding for plain indirect
 * exactly.
 *
 * CCR: R0014's own SUB.B/W formula reused unchanged, re-confirmed via
 * a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word) at BOTH sizes, identical to R0099's own `.L`
 * finding.
 *
 * TWO fallible Memory operations per size (extension-word read, then
 * source read); on either failure, `cpu` is completely unmodified and
 * `pc` is NOT advanced.
 *
 * No A7 exception: Displacement addressing has no auto-modify side
 * effect at all.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect-byte/word/postincrement-byte/word/
 * predecrement-byte/word/displacement-long-both-directions/Dn,Dn rows
 * (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 100th
 * consecutive Release. See
 * releases/R0101_CPU_Sub_Displacement_Byte_Word/specs/sub_di_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_B_DI_DN_MATCH ((uint16_t)0x9028u)
#define AM_CPU_OPCODE_SUB_W_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_W_DI_DN_MATCH ((uint16_t)0x9068u)

/*
 * SUB.B Dn,(d16,An) / SUB.W Dn,(d16,An) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0101's own byte/word second wave
 * for the WRITE (read-modify-write-plus-extension-word) direction,
 * closing SUB's own Displacement mechanism entirely - the FOURTH SUB
 * addressing-mode mechanism to reach full completion, mirroring ADD's
 * own R0071 write-direction counterpart and R0100's own `.L`-size
 * write-direction finding.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0100), ea-mode stays `101`
 * (displacement). `AM_CPU_OPCODE_SUB_B_DN_DI_MATCH = 0x9128` (from
 * R0090's own `0x9110`, the established `+0x18` ea-mode step R0100
 * already used deriving `0x91A8` from `0x9190`).
 * `AM_CPU_OPCODE_SUB_W_DN_DI_MATCH = 0x9168` (from R0090's own
 * `0x9150`, same `+0x18` step). Verified via direct bit construction
 * and cross-checked against the cached Musashi opcode-table source
 * (the general `sub 8/16 re .` catch-all rows, allowed-ea legend
 * `A+-DXWL...` - the `D` letter confirms `(d16,An)` as a legal
 * destination class at these sizes too).
 *
 * THREE FALLIBLE MEMORY OPERATIONS PER SIZE, identical count to R0100's
 * own `.L`-size finding: the extension-word read (attempted FIRST, at
 * `pc+2`), then the destination read (at the extension-word-derived
 * effective address), then the destination write (at that SAME
 * address). On ANY of the three failing, `cpu` is left completely
 * unmodified and `pc` is NOT advanced. In this project's own flat
 * Memory model, the destination read and write share one bounds check
 * at one address, so a genuinely separate "read succeeds, write
 * fails" scenario does not exist.
 *
 * READ-MODIFY-WRITE at narrow width, re-confirmed fresh via Musashi's
 * own `M68KMAKE_OP(sub, 8/16, ., di)` - combines R0100's own `.L`-size
 * write-direction ordering with R0090's own byte/word write-direction
 * finding for plain indirect (genuine narrow `m68ki_read_8`/`_16` and
 * `m68ki_write_8`/`_16` pair, NOT a wider read/write masked down).
 *
 * CCR: R0090's own byte/word write-direction formula reused unchanged.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word) at BOTH sizes, identical to R0101's own read-
 * direction finding.
 *
 * No A7 exception: Displacement addressing has no auto-modify side
 * effect in either direction.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own displacement-read/plain-indirect-write/postincrement-
 * write/predecrement-write/displacement-long-both-directions/Dn,Dn
 * rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 101st
 * consecutive Release. See
 * releases/R0102_CPU_Sub_Displacement_Write_Byte_Word/specs/sub_dn_di_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_B_DN_DI_MATCH ((uint16_t)0x9128u)
#define AM_CPU_OPCODE_SUB_W_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_W_DN_DI_MATCH ((uint16_t)0x9168u)

/*
 * SUB.L (d8,An,Xn),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the FIFTH of SUB's own ten addressing-mode mechanisms -
 * Indexed, mirroring ADD's own R0072 establishment pattern (itself
 * mirroring MOVE's own R0041). Deliberately scoped to `.L` only, read
 * direction only, mirroring R0087's/R0091's/R0095's/R0099's own "long
 * first, new mechanism in isolation" pattern.
 *
 * Same MASK shape (`0xF1F8`) as every SUB row so far - only the
 * effective-address MODE field changes, from `010` (plain indirect,
 * R0087) to `110` (indexed). `AM_CPU_OPCODE_SUB_L_IX_DN_MATCH =
 * 0x90B0` (from `0x9090`, the identical `+0x20` ea-mode step ADD's own
 * R0072 used deriving `0xD0B0` from `0xD090`). Verified via direct bit
 * construction and cross-checked against the cached Musashi
 * opcode-table row (the general `sub 32 er .` catch-all, allowed-ea
 * legend `A+-DXWLdxI` - the `X` letter confirms `(d8,An,Xn)` as a
 * legal source class).
 *
 * *** THE BRIEF EXTENSION WORD FORMAT - REUSED UNCHANGED FROM MOVE'S
 * OWN R0041/ADD'S OWN R0072 FINDING, RE-VERIFIED FRESH AGAINST THE
 * CACHED MUSASHI SOURCE RATHER THAN ASSUMED TO TRANSFER MERELY BECAUSE
 * ALL THREE ARE "EXTENSION-WORD MECHANISMS" ***: a genuinely DIFFERENT
 * shape from Displacement's own simple 16-bit signed field (R0099).
 * The 16-bit extension word (fetched at `pc+2`, same as Displacement)
 * packs FOUR sub-fields: bit 15 = index register type (0=Dn, 1=An),
 * bits 14-12 = index register number, bit 11 = index size
 * (0=sign-extended word, 1=full long), bits 7-0 = an 8-bit signed
 * displacement (bits 10-8 always zero on the plain MC68000, no scale
 * factor). The effective address is a THREE-TERM SUM:
 * `An + Xn(sign-extended per its own size bit) + sign-extend(d8)`.
 *
 * `read_address_register` (R0025) is reused unchanged for BOTH the
 * base register AND (when the index type bit selects an address
 * register) the index register itself - confirming this helper is
 * reusable even when called twice in the same handler for two
 * DIFFERENT register roles, re-confirmed for SUB (already confirmed
 * for ADD at R0072).
 *
 * TWO fallible Memory operations (the extension-word read AND the
 * effective-address read) - identical failure shape to R0099's own
 * Displacement finding: on EITHER failure, `cpu` is left completely
 * unmodified and `pc` is NOT advanced.
 *
 * CCR: IDENTICAL formula to R0087's own plain-indirect finding.
 *
 * No A7 exception on the BASE register (no auto-modify at all, same
 * as Displacement). The INDEX register CAN independently be A7 -
 * `read_address_register`'s own existing A7-aliasing (usp/ssp) applies
 * identically whether the register plays the base role or the index
 * role, re-confirmed via a dedicated test.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word), identical to Displacement's own finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/Dn,Dn rows (different ea-mode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 104th
 * consecutive Release. `read_address_register` (R0025) and MOVE's own
 * R0041 brief-extension-word decode are reused unchanged - a
 * data-flow-level composition of already-proven pieces, not a new
 * subsystem relationship or dispatch shape. See
 * releases/R0105_CPU_Sub_Indexed/specs/sub_ix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_L_IX_DN_MATCH ((uint16_t)0x90B0u)

/*
 * SUB.L Dn,(d8,An,Xn) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0105's own write-direction mirror - a read-modify-write
 * (like R0088's own plain-indirect finding) PLUS the brief-extension-
 * word fetch R0105 already established. Same MASK shape (`0xF1F8`),
 * opmode `110` (long, `Dn,<ea>`, same as R0088) combined with ea-mode
 * `110` (indexed, same as R0105). `AM_CPU_OPCODE_SUB_L_DN_IX_MATCH =
 * 0x91B0` (from R0088's own `0x9190`, the identical `+0x20` ea-mode
 * step R0105 already used deriving `0x90B0` from `0x9090`). Verified
 * via direct bit construction and cross-checked against the cached
 * Musashi opcode-table row (the general `sub 32 re .` catch-all,
 * allowed-ea legend `A+-DXWL...` - the `X` letter confirms
 * `(d8,An,Xn)` as a legal destination class too).
 *
 * THREE FALLIBLE MEMORY OPERATIONS, mirroring R0100's own Displacement-
 * write finding structurally: the extension-word read (attempted
 * FIRST, at `pc+2`), then the destination read (at the three-term-sum
 * effective address), then the destination write (at that SAME
 * address). On ANY of the three failing, `cpu` is left completely
 * unmodified and `pc` is NOT advanced. In this project's own flat
 * Memory model, the destination read and write share one bounds check
 * at one address, so a genuinely separate "read succeeds, write fails"
 * scenario does not exist.
 *
 * CCR: identical formula to R0088's own finding, unaffected by the
 * indexed effective address - re-confirmed via a four-quadrant matrix.
 *
 * No A7 exception on the BASE register (no auto-modify in either
 * direction); the INDEX register can independently be A7, re-confirmed
 * via a dedicated test in both privilege modes, mirroring R0105's own
 * read-direction finding.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word), identical to R0105's own read-direction finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/indexed-read/Dn,Dn rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 105th
 * consecutive Release. `read_address_register` (R0025) is reused
 * unchanged, now combined with a read-modify-write AND a brief-
 * extension-word fetch for the first time in SUB's own history - a
 * data-flow-level composition of two already-proven mechanisms
 * (R0088's own read-modify-write shape, R0105's own brief-extension-
 * word-first ordering), not a new subsystem relationship or dispatch
 * shape. See
 * releases/R0106_CPU_Sub_Indexed_Write/specs/sub_dn_ix_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_L_DN_IX_MATCH ((uint16_t)0x91B0u)

/*
 * SUB.B (d8,An,Xn),Dn / SUB.W (d8,An,Xn),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0105's own byte/word second wave
 * for the READ direction, mirroring R0089's/R0092's/R0097's/R0101's
 * own analogous byte/word waves for the prior mechanisms.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0105), ea-mode stays `110`
 * (indexed). `AM_CPU_OPCODE_SUB_B_IX_DN_MATCH = 0x9030` (from R0089's
 * own `0x9010`, the identical `+0x20` ea-mode step R0105 already used
 * deriving `0x90B0` from `0x9090`). `AM_CPU_OPCODE_SUB_W_IX_DN_MATCH =
 * 0x9070` (from R0089's own `0x9050`, same `+0x20` step). Verified via
 * direct bit construction and cross-checked against the cached
 * Musashi opcode-table source (the general `sub 8/16 er .` catch-all
 * rows, allowed-ea legend `A+-DXWLdxI` - the `X` letter confirms
 * `(d8,An,Xn)` as a legal source class at these sizes too).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * extension-word-derived effective address), NOT a wider read masked
 * down - mirroring R0089's own byte/word finding for plain indirect
 * exactly.
 *
 * CCR: R0014's own SUB.B/W formula reused unchanged, re-confirmed via
 * a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word) at BOTH sizes, identical to R0105's own `.L` finding.
 *
 * TWO fallible Memory operations per size (extension-word read, then
 * effective-address read); on either failure, `cpu` is completely
 * unmodified and `pc` is NOT advanced.
 *
 * No A7 exception at either size, for either the base or the index
 * register: Indexed addressing has no auto-modify side effect at all,
 * re-confirmed at byte/word width.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect-byte/word/postincrement-byte/word/
 * predecrement-byte/word/displacement-byte/word/indexed-long-both-
 * directions/Dn,Dn rows (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 106th
 * consecutive Release. See
 * releases/R0107_CPU_Sub_Indexed_Byte_Word/specs/sub_ix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_B_IX_DN_MATCH ((uint16_t)0x9030u)
#define AM_CPU_OPCODE_SUB_W_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_W_IX_DN_MATCH ((uint16_t)0x9070u)

/*
 * SUB.B Dn,(d8,An,Xn) / SUB.W Dn,(d8,An,Xn) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0105's own byte/word second wave
 * for the WRITE (read-modify-write-plus-brief-extension-word)
 * direction, mirroring R0090's/R0094's/R0098's/R0102's own analogous
 * byte/word waves for the prior mechanisms' own write direction. WITH
 * THIS PAIR, SUB's own Indexed mechanism reaches 100% COMPLETION at
 * all three sizes, both directions - the FIFTH SUB addressing-mode
 * mechanism to reach that state.
 *
 * Same MASK shape (`0xF1F8`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0106), ea-mode stays `110`
 * (indexed). `AM_CPU_OPCODE_SUB_B_DN_IX_MATCH = 0x9130` (from R0090's
 * own `0x9110`, the identical `+0x20` ea-mode step R0106 already used
 * deriving `0x91B0` from `0x9190`). `AM_CPU_OPCODE_SUB_W_DN_IX_MATCH =
 * 0x9170` (from R0090's own `0x9150`, same `+0x20` step). Verified via
 * direct bit construction and cross-checked against the cached
 * Musashi opcode-table source (the general `sub 8/16 re .` catch-all
 * rows, allowed-ea legend `A+-DXWL...` - the `X` letter confirms
 * `(d8,An,Xn)` as a legal destination class too).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that
 * both forms are genuine READ-MODIFY-WRITE at their own narrow width -
 * a direct `m68ki_read_8`/`write_8` (or `_16`) pair at the
 * three-term-sum effective address, NOT a wider 32-bit read/write
 * masked down.
 *
 * *** ORDERING, unchanged from R0106's own `.L`-size finding: the
 * brief extension word is read FIRST (at `pc+2`), and the
 * read-modify-write happens at the resulting effective address -
 * THREE fallible Memory operations per size (extension word,
 * destination read, destination write).
 *
 * No A7 exception at either size, for the same reason as the read
 * direction above (R0107) - re-confirmed for both the base and index
 * register roles on the write-back direction too.
 *
 * CCR: R0014's own byte/word SUB formula reused unchanged, re-confirmed
 * via a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word) at every size.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect-byte/word-write/postincrement-byte/
 * word-write/predecrement-byte/word-write/displacement-byte/word-
 * write/indexed-long-both-directions/indexed-byte/word-read/Dn,Dn rows
 * (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 107th
 * consecutive Release. See
 * releases/R0108_CPU_Sub_Indexed_Write_Byte_Word/specs/sub_dn_ix_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_B_DN_IX_MATCH ((uint16_t)0x9130u)
#define AM_CPU_OPCODE_SUB_W_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUB_W_DN_IX_MATCH ((uint16_t)0x9170u)

/*
 * SUB.L (xxx).W,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the SIXTH SUB addressing-mode mechanism - Absolute Short,
 * mirroring ADD's own R0075 establishment pattern (itself mirroring
 * MOVE's own R0045). Deliberately scoped to `.L` only, read direction
 * only, mirroring R0087's/R0091's/R0095's/R0099's/R0105's own "long
 * first, new mechanism in isolation" pattern. THE FIRST SUB MECHANISM
 * LIVING IN MC68000 ADDRESSING MODE 111 (the "extended" mode) AND THE
 * FIRST WITH NO ADDRESS-REGISTER ROLE AT ALL.
 *
 * *** A NEW MASK SHAPE, re-verified fresh rather than assumed to
 * transfer merely because ADD's own R0075 already established it for
 * a sibling mnemonic: unlike every prior SUB addressing-mode row
 * (ea-mode 010 through 110), whose own low 3 bits (the An/Xn register
 * field) were always WILDCARDED, this mode's own low 3 bits are a
 * SUB-MODE SELECTOR (000 = absolute short, 001 = absolute long,
 * 010/011 = PC-relative forms, 100 = immediate) - a FIXED part of the
 * pattern, not a variable register. `AM_CPU_OPCODE_SUB_L_AW_DN_MASK =
 * 0xF1FF` (not `0xF1F8` - the low 3 bits are now FIXED, distinguishing
 * this sub-form from absolute long/PC-relative/immediate, all of
 * which share the same mode-111 top bits; the opmode field bits 8-6
 * and the destination register field bits 11-9 remain wildcarded,
 * exactly as ADD's own R0075/MOVE's own R0045 finding established).
 * `AM_CPU_OPCODE_SUB_L_AW_DN_MATCH = 0x90B8` (opmode `010`, long
 * `<ea>,Dn`, same as R0087, combined with ea-mode `111` and sub-mode
 * `000`). Verified via direct bit construction and cross-checked
 * against the cached Musashi opcode-table row (the general `sub 32
 * er .` catch-all, allowed-ea legend `A+-DXWLdxI` - the `W` letter
 * confirms absolute short as a legal source class, no dedicated named
 * row needed).
 *
 * Effective address = sign-extend(16-bit extension word) to 32 bits -
 * a real MC68000 hardware fact, reused unchanged from MOVE's own
 * R0045/ADD's own R0075 finding. No `read_address_register` call at
 * all - the first SUB addressing-mode handler with zero register
 * reads for its own address computation.
 *
 * A7 ALIASING: NOT APPLICABLE. This is the first SUB addressing mode
 * where this is true by construction (no register operand at all),
 * a THIRD distinct reason (after "no auto-modify" for displacement/
 * indexed) for A7-independence, re-confirmed for SUB.
 *
 * Two sequential fallible Memory reads (extension word, then effective
 * address), reapplying R0099's own two-step-fallible-read discipline
 * unchanged.
 *
 * CCR: IDENTICAL formula to R0087's own plain-indirect finding.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit extension word),
 * the same one-extension-word shape as Displacement's own `.L` form
 * (R0099), reapplied here with no register-addend term.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/Dn,Dn rows (different ea-mode or opmode) -
 * SUB's own FIRST SIX-sibling non-collision proof.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 108th
 * consecutive Release. ADR-0005 (CPU-Memory interaction) is unaffected
 * - the same `am_memory_read16`/`read32` primitives. ADR-0007 (opcode
 * dispatch table) is unaffected - one more row with its own MASK/MATCH
 * pair; a mode whose own low 3 bits happen to be fixed rather than
 * wildcarded is still exactly one row, decoded exactly like every
 * other row. See
 * releases/R0109_CPU_Sub_Absolute_Short/specs/sub_aw_dn_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_L_AW_DN_MATCH ((uint16_t)0x90B8u)

/*
 * SUB.L Dn,(xxx).W (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of SUB.L (xxx).W,Dn (R0109)
 * above - a read-modify-write, reapplying R0100's own displacement-
 * write shape (extension word fetched FIRST, then a read-modify-write
 * at the resulting effective address) but with R0109's own no-base-
 * register address computation instead of R0100's own base-plus-
 * displacement formula.
 *
 * *** SAME MASK SHAPE AS R0109, NOT MOVE's OWN WRITE-DIRECTION SHAPE
 * ***: re-verified fresh rather than assumed, exactly as ADD's own
 * R0075/R0076 pair already established for a sibling mnemonic. MOVE's
 * own write direction needed a COMPLETELY DIFFERENT mask because
 * MOVE's own opcode format packs TWO independent addressing fields
 * into one opcode word; SUB has no such second field - only the
 * opmode field (bits 8-6) changes to select direction, the same
 * pattern R0088/R0093/R0096/R0100/R0106 already established for every
 * prior SUB mechanism. `AM_CPU_OPCODE_SUB_L_DN_AW_MASK = 0xF1FF`
 * (identical to R0109's own mask - unchanged). `AM_CPU_OPCODE_SUB_L_
 * DN_AW_MATCH = 0x91B8` (from R0109's own `0x90B8`, the identical
 * `+0x100` opmode step R0088 first used deriving `0x9190` from
 * `0x9090` - opmode `010` to `110`). Verified via direct bit
 * construction and cross-checked against the cached Musashi
 * opcode-table row (the general `sub 32 re .` catch-all, allowed-ea
 * legend includes `W` for absolute short as a legal destination
 * class).
 *
 * Effective address: identical formula to R0109's own read direction
 * - `sign_extend(extension word)` IS the address, no base register
 * read at all, reused unchanged.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that
 * this is a genuine READ-MODIFY-WRITE - a direct `m68ki_read_32`/
 * `write_32` pair at the sign-extended effective address, NOT a
 * plain overwrite.
 *
 * THREE fallible Memory operations (extension word, destination read,
 * destination write), the same count R0100's own Displacement-write
 * mechanism used - re-confirmed fresh via direct inspection rather
 * than assumed to transfer merely because both are "write-direction
 * mechanisms with an extension word."
 *
 * A7 ALIASING: NOT APPLICABLE, same reason as R0109's own read
 * direction - no register operand at all.
 *
 * CCR: IDENTICAL formula to R0088's own plain-indirect write-direction
 * finding.
 *
 * PC advancement: pc += 4, same as R0109's own read direction.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/Dn,Dn/R0109's-own-read-direction rows
 * (different ea-mode, opmode, or sub-mode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 109th
 * consecutive Release. See
 * releases/R0110_CPU_Sub_Absolute_Short_Write/specs/sub_dn_aw_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_L_DN_AW_MATCH ((uint16_t)0x91B8u)

/*
 * SUB.B (xxx).W,Dn / SUB.W (xxx).W,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0109's own byte/word second wave
 * for the read direction, mirroring R0089's/R0092's/R0097's/R0101's/
 * R0107's own analogous byte/word waves for the prior five mechanisms.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0109), ea-mode/sub-mode stay
 * `111`/`000` (absolute short). `AM_CPU_OPCODE_SUB_B_AW_DN_MATCH =
 * 0x9038` (from R0109's own `0x90B8`, subtracting the `010` opmode's
 * own `0x80` contribution - opmode occupies bits 8-6, weight `0x40`
 * per step, so byte's own `000` contributes `0x00`).
 * `AM_CPU_OPCODE_SUB_W_AW_DN_MATCH = 0x9078` (word's own `001`
 * contributes `0x40`). Verified via direct bit construction (cross-
 * checked against R0089's own AI-mode finding: `0x9090` [long, AI] -
 * `0x80` = `0x9010` [byte, AI], matching `AM_CPU_OPCODE_SUB_B_AI_DN_MATCH`
 * exactly - the same `0x40`-per-opmode-step arithmetic, independently
 * confirmed at a different ea-mode) and against the cached Musashi
 * opcode-table source (the general `sub 8/16 er .` catch-all rows,
 * allowed-ea legend includes `W` for absolute short at these sizes
 * too).
 *
 * No register operand at all, no A7 involvement whatsoever, at either
 * size - re-confirmed explicitly (not silently omitted), the same
 * THIRD reason as R0109's own `.L` finding: there is no register to
 * begin with.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down.
 *
 * CCR: R0014's own SUB.B/W formula reused unchanged, re-confirmed via
 * a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit absolute-address
 * extension word) at every size, identical to R0109's own `.L`
 * finding.
 *
 * TWO fallible Memory operations per size (extension word, then the
 * effective-address read) - identical shape to R0109's own `.L`-size
 * finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/indexed-byte/word/absolute-short-long/Dn,Dn rows
 * (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 110th
 * consecutive Release. See
 * releases/R0111_CPU_Sub_Absolute_Short_Byte_Word/specs/sub_aw_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_B_AW_DN_MATCH ((uint16_t)0x9038u)
#define AM_CPU_OPCODE_SUB_W_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_W_AW_DN_MATCH ((uint16_t)0x9078u)

/*
 * SUB.B Dn,(xxx).W / SUB.W Dn,(xxx).W (Motorola MC68000 Family
 * Programmer's Reference Manual): R0110's own byte/word second wave
 * for the WRITE (read-modify-write-plus-extension-word, no base
 * register) direction, mirroring R0090's/R0094's/R0098's/R0102's/
 * R0108's own analogous byte/word waves for the prior mechanisms' own
 * write direction. WITH THIS PAIR, SUB's own Absolute Short mechanism
 * reaches 100% COMPLETION at all three sizes, both directions - the
 * SIXTH SUB addressing-mode mechanism to reach that state.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0110), ea-mode/sub-mode stay
 * `111`/`000`. `AM_CPU_OPCODE_SUB_B_DN_AW_MATCH = 0x9138` (from
 * R0110's own `0x91B8`, the identical `0x40`-per-opmode-step
 * arithmetic: `100`'s own contribution is `0x100`, vs `110`'s own
 * `0x180`, a `-0x80` step). `AM_CPU_OPCODE_SUB_W_DN_AW_MATCH = 0x9178`
 * (`101`'s own contribution is `0x140`, a `-0x40` step from `110`).
 * Verified via direct bit construction and cross-checked against the
 * cached Musashi opcode-table source (the general `sub 8/16 re .`
 * catch-all rows, allowed-ea legend includes `W` for absolute short as
 * a legal destination class too).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that
 * both forms are genuine READ-MODIFY-WRITE at their own narrow width -
 * a direct `m68ki_read_8`/`write_8` (or `_16`) pair at the
 * sign-extended-extension-word effective address, NOT a wider 32-bit
 * read/write masked down.
 *
 * *** ORDERING, unchanged from R0110's own `.L`-size finding: the
 * extension word is read FIRST (at `pc+2`), sign-extended directly to
 * the effective address (no register read at all), and the
 * read-modify-write happens there - THREE fallible Memory operations
 * per size (extension word, destination read, destination write).
 *
 * No register operand at all, no A7 involvement whatsoever, at either
 * size - re-confirmed for the write-back direction too, the same
 * reason as the read direction above.
 *
 * CCR: R0014's own byte/word SUB formula reused unchanged, re-confirmed
 * via a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit absolute-address
 * extension word) at every size.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect-byte/word-write/postincrement-byte/
 * word-write/predecrement-byte/word-write/displacement-byte/word-
 * write/indexed-byte/word-write/absolute-short-read/Dn,Dn rows
 * (different ea-mode or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 111th
 * consecutive Release. See
 * releases/R0112_CPU_Sub_Absolute_Short_Write_Byte_Word/specs/sub_dn_aw_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_B_DN_AW_MATCH ((uint16_t)0x9138u)
#define AM_CPU_OPCODE_SUB_W_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_W_DN_AW_MATCH ((uint16_t)0x9178u)

/*
 * SUB.L (xxx).L,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the SEVENTH SUB addressing-mode mechanism - Absolute Long,
 * MC68000 mode 111 with register-field sub-selector `001` (fixed,
 * distinct from Absolute Short's own `000`). Establishes the
 * mechanism first at `.L` size, read direction, mirroring ADD's own
 * R0078 establishment pattern (itself mirroring MOVE's own R0049).
 *
 * Same MASK shape as R0109 (`0xF1FF`) - only the MATCH's own low 3
 * bits change from `000` to `001`. `AM_CPU_OPCODE_SUB_L_AL_DN_MATCH =
 * 0x90B9` (from R0109's own `0x90B8`, flipping bit 0 to select
 * sub-mode `001` instead of `000`). Verified via direct bit
 * construction and cross-checked against ADD's own R0078 finding
 * (`0xD0B8` -> `0xD0B9`, the identical bit-0 flip) and the cached
 * Musashi opcode-table row (the general `sub 32 er .` catch-all,
 * allowed-ea legend `A+-DXWLdxI` - the `L` letter confirms absolute
 * long as a legal source class).
 *
 * *** RE-VERIFIED, NOT ASSUMED: only TWO fallible Memory operations,
 * not three ***. A GENUINE FACT reused directly from ADD's own R0078
 * finding (itself reused from MOVE's own R0049): the 32-bit absolute
 * address is read with a SINGLE `am_memory_read32` call at `pc+2`, NOT
 * two separate 16-bit reads combined by hand - `am_memory_read32`
 * already reads its own four bytes most-significant-byte-first,
 * exactly the real MC68000's own big-endian instruction-stream
 * convention for a 32-bit value spanning two consecutive extension
 * words. No sign-extension either - the 32-bit value read directly IS
 * the address, since it is already full-width (unlike Absolute
 * Short's own 16-bit value). This means Absolute Long's own handler
 * has only TWO fallible Memory operations (the address-word read,
 * then the effective-address read) for the READ direction, the SAME
 * count as every prior SUB read-direction mechanism with an extension
 * word (R0099/R0105/R0109) - NOT three.
 *
 * PC advancement: pc += 6 (opcode word + FOUR bytes forming the 32-bit
 * absolute address) - a NEW advancement amount for SUB, never used
 * before in SUB's own history (every prior SUB addressing mode used
 * only `pc += 2` or `pc += 4`), but already established by MOVE's own
 * R0049 and ADD's own R0078.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as Absolute
 * Short (R0109-R0112) - no register operand at all.
 *
 * CCR: IDENTICAL formula to R0087's own plain-indirect finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/Dn,Dn rows (different ea-mode,
 * sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 112th
 * consecutive Release. ADR-0005/ADR-0007 unaffected, same reasoning as
 * R0109's own doc comment - the handler's own two-sequential-fallible-
 * operation shape is instruction-level data flow, not a new dispatch
 * mechanism. See
 * releases/R0113_CPU_Sub_Absolute_Long/specs/sub_al_dn_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_L_AL_DN_MATCH ((uint16_t)0x90B9u)

/*
 * SUB.L Dn,(xxx).L (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of SUB.L (xxx).L,Dn (R0113)
 * above - a read-modify-write, reapplying R0110's own Absolute-Short-
 * write shape (address word fetched FIRST, then a read-modify-write
 * at the resulting effective address) but with R0113's own single-
 * 32-bit-read address formula instead of R0109's own 16-bit
 * sign-extended one.
 *
 * Same MASK shape as R0113 (`0xF1FF`). `AM_CPU_OPCODE_SUB_L_DN_AL_MASK
 * = 0xF1FF` (identical to R0113's own mask - unchanged).
 * `AM_CPU_OPCODE_SUB_L_DN_AL_MATCH = 0x91B9` (from R0113's own
 * `0x90B9`, the identical `+0x100` opmode step R0088 first used
 * deriving `0x9190` from `0x9090` - opmode `010` to `110`). Verified
 * via direct bit construction and cross-checked against the cached
 * Musashi opcode-table row (the general `sub 32 re .` catch-all,
 * allowed-ea legend includes `L` for absolute long as a legal
 * destination class too).
 *
 * Effective address: identical formula to R0113's own read direction
 * - a single `am_memory_read32` call at `pc+2` gives the address
 * directly, no sign-extension, no base register read at all, reused
 * unchanged.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that
 * this is a genuine READ-MODIFY-WRITE - a direct `m68ki_read_32`/
 * `write_32` pair at the directly-read effective address, NOT a plain
 * overwrite.
 *
 * THREE fallible Memory operations (address word, destination read,
 * destination write), the SAME count R0110's own Absolute-Short-write
 * mechanism used - re-confirmed fresh via direct inspection rather
 * than assumed to transfer merely because both are "write-direction
 * mechanisms with an address extension."
 *
 * A7 ALIASING: NOT APPLICABLE, same reason as R0113's own read
 * direction - no register operand at all.
 *
 * CCR: IDENTICAL formula to R0088's own plain-indirect write-direction
 * finding.
 *
 * PC advancement: pc += 6, same as R0113's own read direction.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/R0113's-own-read-direction rows
 * (different ea-mode, sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 113th
 * consecutive Release. See
 * releases/R0114_CPU_Sub_Absolute_Long_Write/specs/sub_dn_al_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_L_DN_AL_MATCH ((uint16_t)0x91B9u)

/*
 * SUB.B (xxx).L,Dn / SUB.W (xxx).L,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0113's own byte/word second wave
 * for the read direction, mirroring R0089's/R0092's/R0097's/R0101's/
 * R0107's/R0111's own analogous byte/word waves for the prior six
 * mechanisms. The cached Musashi opcode-table source's own `sub 8/16
 * er .` catch-all rows' own allowed-ea legend (`A+-DXWLdxI`) lists `L`
 * (absolute long) alongside `W` (absolute short) as separate legal
 * source classes at both narrow sizes.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0113), ea-mode/sub-mode stay
 * `111`/`001` (absolute long). `AM_CPU_OPCODE_SUB_B_AL_DN_MATCH =
 * 0x9039` (from R0113's own `0x90B9`, subtracting the `010` opmode's
 * own `0x80` contribution). `AM_CPU_OPCODE_SUB_W_AL_DN_MATCH = 0x9079`
 * (word's own `001` contributes `0x40`). Verified via direct bit
 * construction, cross-checked against R0114's own write-direction
 * finding (`0x9039 + 6*0x40 = 0x91B9`, matching R0114's own MATCH
 * exactly) and against the cached Musashi source.
 *
 * No register operand at all, no A7 involvement whatsoever, at either
 * size - re-confirmed explicitly, the same by-construction reason as
 * R0113's own `.L` finding.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down.
 *
 * CCR: R0014's own SUB.B/W formula reused unchanged, re-confirmed via
 * a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 6 (opcode word + four address bytes) at every
 * size, identical to R0113's own `.L` finding.
 *
 * TWO fallible Memory operations per size (address word, then the
 * effective-address read) - identical shape to R0113's own `.L`-size
 * finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/absolute-long-`.L`/Dn,Dn rows
 * (different ea-mode, sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 114th
 * consecutive Release. See
 * releases/R0115_CPU_Sub_Absolute_Long_Byte_Word/specs/sub_al_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_B_AL_DN_MATCH ((uint16_t)0x9039u)
#define AM_CPU_OPCODE_SUB_W_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_W_AL_DN_MATCH ((uint16_t)0x9079u)

/*
 * SUB.B Dn,(xxx).L / SUB.W Dn,(xxx).L (Motorola MC68000 Family
 * Programmer's Reference Manual): R0114's own byte/word second wave
 * for the WRITE (read-modify-write-plus-address-extension, no base
 * register) direction, mirroring R0090's/R0094's/R0098's/R0102's/
 * R0108's/R0112's own analogous byte/word waves for the prior
 * mechanisms' own write direction. WITH THIS PAIR, SUB's own Absolute
 * Long mechanism reaches 100% COMPLETION at all three sizes, both
 * directions - the SEVENTH SUB addressing-mode mechanism to reach
 * that state.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `100`=byte, `101`=word (vs `110`=long, R0114), ea-mode/sub-mode stay
 * `111`/`001`. `AM_CPU_OPCODE_SUB_B_DN_AL_MATCH = 0x9139` (from
 * R0114's own `0x91B9`, the identical `0x40`-per-opmode-step
 * arithmetic: `100`'s own contribution is `0x100`, vs `110`'s own
 * `0x180`, a `-0x80` step). `AM_CPU_OPCODE_SUB_W_DN_AL_MATCH = 0x9179`
 * (`101`'s own contribution is `0x140`, a `-0x40` step). Verified via
 * direct bit construction and cross-checked against the cached
 * Musashi opcode-table source (the general `sub 8/16 re .` catch-all
 * rows, allowed-ea legend includes `L` for absolute long as a legal
 * destination class too).
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that
 * both forms are genuine READ-MODIFY-WRITE at their own narrow width -
 * a direct `m68ki_read_8`/`write_8` (or `_16`) pair at the directly-
 * read effective address, NOT a wider 32-bit read/write masked down.
 *
 * *** ORDERING, unchanged from R0114's own `.L`-size finding: the
 * address word is read FIRST (at `pc+2`, 4 bytes), giving the
 * effective address directly (no sign-extension, no register read at
 * all), and the read-modify-write happens there - THREE fallible
 * Memory operations per size (address word, destination read,
 * destination write).
 *
 * No register operand at all, no A7 involvement whatsoever, at either
 * size - re-confirmed for the write-back direction too, the same
 * reason as the read direction above.
 *
 * CCR: R0014's own byte/word SUB formula reused unchanged, re-confirmed
 * via a four-quadrant boundary matrix per size.
 *
 * PC advancement: pc += 6 (opcode word + four address bytes) at every
 * size.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect-byte/word-write/postincrement-byte/
 * word-write/predecrement-byte/word-write/displacement-byte/word-
 * write/indexed-byte/word-write/absolute-short-write/absolute-long-
 * `.L`/absolute-long-read/Dn,Dn rows (different ea-mode, sub-mode, or
 * opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 115th
 * consecutive Release. See
 * releases/R0116_CPU_Sub_Absolute_Long_Write_Byte_Word/specs/sub_dn_al_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_B_DN_AL_MATCH ((uint16_t)0x9139u)
#define AM_CPU_OPCODE_SUB_W_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_W_DN_AL_MATCH ((uint16_t)0x9179u)

/*
 * SUB.L (d16,PC),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the EIGHTH SUB addressing-mode mechanism - PC-relative
 * Displacement, MC68000 mode 111 with register-field sub-selector
 * `010` (fixed, distinct from Absolute Short's own `000` and Absolute
 * Long's own `001`). Establishes the mechanism first at `.L` size,
 * read direction, mirroring ADD's own R0081 establishment pattern
 * (itself mirroring MOVE's own R0053).
 *
 * Same MASK shape as R0109/R0113 (`0xF1FF`) - only the MATCH's own low
 * 3 bits change to `010`. `AM_CPU_OPCODE_SUB_L_PCDI_DN_MATCH = 0x90BA`
 * (from R0109's own `0x90B8`, setting bits 2-0 to `010`). Verified via
 * direct bit construction and independently re-confirmed via direct
 * inspection of the cached Musashi opcode-table source (`sub 32 er .`
 * row, allowed-ea legend `A+-DXWLdxI` - the lowercase `d` letter
 * confirms PC-relative displacement as a legal source class).
 *
 * *** THE KEY NEW FACT, reused directly from ADD's own R0081/MOVE's
 * own R0053 finding, re-verified here against the cached Musashi
 * source rather than assumed: the base value is the address OF THE
 * EXTENSION WORD ITSELF - `cpu->pc + 2`, the exact same address
 * already used as the extension-word READ LOCATION, now ALSO reused
 * as the arithmetic BASE. NOT the opcode word's own address, and NOT
 * the address of the following instruction.
 *
 * Effective address = (cpu->pc + 2) + sign-extend(16-bit displacement
 * read from that same address) - reapplying R0099's own extension-
 * word-read-then-sign-extend-then-add idiom unchanged, with `pc + 2`
 * substituted for `read_address_register(cpu, reg_an)`. No
 * `read_address_register` call at all - the base is the program
 * counter, not any entry in `cpu->d[]`/`cpu->a[]`, a genuinely NEW
 * register role for SUB (every prior SUB mechanism's own base, when
 * it had one, came from the A0-A7 file).
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
 * CONSTRUCTION, INDEPENDENTLY RE-CONFIRMED FOR SUB (not merely
 * assumed from ADD's own R0081/MOVE's own R0053 finding): direct
 * inspection of the cached Musashi source's own `sub 32 re .` row
 * shows allowed-ea legend `A+-DXWL...` - the lowercase `d`/`x`/`I`
 * letters are ABSENT (shown as `.`), confirming PC-relative
 * displacement, PC-relative indexed, and Immediate are NOT legal
 * destination classes for SUB, exactly mirroring ADD's own finding.
 * Every SUB addressing-mode mechanism so far (R0087-R0116) established
 * a read-direction Release later mirrored by a write-direction
 * Release - this mechanism explicitly BREAKS that pattern,
 * permanently, not merely "not yet implemented."
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word), identical to Displacement addressing's own `.L`
 * form (R0099).
 *
 * A7 ALIASING: NOT APPLICABLE, for a different reason than Absolute
 * Short/Long (R0109-R0116): there is no An/Dn register operand of any
 * kind - the base is the program counter itself.
 *
 * Two sequential fallible Memory reads (extension word, then
 * effective address), reapplying R0099's own two-step-fallible-read
 * discipline unchanged.
 *
 * CCR: IDENTICAL formula to R0087's own plain-indirect finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/absolute-long/Dn,Dn rows
 * (different ea-mode, sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 116th
 * consecutive Release. ADR-0005/ADR-0007 unaffected - using `cpu->pc`
 * itself as an address-computation input is instruction semantics,
 * not a new CPU-Memory interaction shape, the same reasoning ADD's
 * own R0081/MOVE's own R0053 doc comments already established. See
 * releases/R0117_CPU_Sub_PC_Relative_Displacement/specs/sub_pcdi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_L_PCDI_DN_MATCH ((uint16_t)0x90BAu)

/*
 * SUB.B/W (d16,PC),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): PC-relative Displacement's own byte/word wave for the read
 * direction - the ONLY remaining wave for this mechanism, since it has
 * no write direction to wave either (real hardware forbids PC-relative
 * destinations for any instruction, independently re-confirmed for
 * SUB at R0117). Mirrors R0089's/R0092's/R0097's/R0101's/R0107's/
 * R0111's/R0115's own analogous byte/word waves for the prior
 * mechanisms' own read directions, and ADD's own R0082 establishment
 * pattern at this same mechanism.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0117), ea-mode/sub-mode stay
 * `111`/`010`. `AM_CPU_OPCODE_SUB_B_PCDI_DN_MATCH = 0x903A` (from
 * R0117's own `0x90BA`, subtracting the `010` opmode's own `0x80`
 * contribution). `AM_CPU_OPCODE_SUB_W_PCDI_DN_MATCH = 0x907A` (word's
 * own `001` contributes `0x40`). Verified via direct bit construction,
 * cross-checked against ADD's own identical opmode-substitution step
 * at this same mechanism (`AM_CPU_OPCODE_ADD_B_PCDI_DN_MATCH =
 * 0xD03A`, `AM_CPU_OPCODE_ADD_W_PCDI_DN_MATCH = 0xD07A`) and the
 * cached Musashi opcode-table source (the general `sub 8/16 er .`
 * catch-all rows, allowed-ea legend includes lowercase `d` for
 * PC-relative displacement at both sizes too - independently
 * re-checked here, not assumed from the `.L`-size R0117 finding).
 *
 * Base formula unchanged from R0117's own `.L` finding: `(cpu->pc + 2)
 * + sign-extend(16-bit displacement)`. No `read_address_register`
 * call at any size - the base is the program counter itself.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down.
 *
 * CCR: R0014's own SUB.B/W formula reused unchanged, re-confirmed via
 * a representative overflow quadrant per size.
 *
 * PC advancement: pc += 4 at every size, identical to R0117's own `.L`
 * finding.
 *
 * TWO fallible Memory operations per size (extension word, then the
 * effective-address read) - identical shape to R0117's own `.L`-size
 * finding.
 *
 * A7 aliasing: NOT APPLICABLE at either size, same reason as R0117's
 * own `.L` finding - PC is architecturally separate from the A0-A7
 * file entirely.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/absolute-long/pcdi-`.L`/Dn,Dn
 * rows (different ea-mode, sub-mode, or opmode).
 *
 * RELEASE GRANULARITY: unlike every prior SUB mechanism (R0087-R0116),
 * which split each byte/word wave into a separate read-direction and
 * write-direction Release, this mechanism has no write direction to
 * split against - byte and word are bundled into ONE Release,
 * mirroring ADD's own R0082 (the identical situation at the identical
 * mechanism: a byte/word wave with no write-direction Release to keep
 * separate, since PC-relative addressing has no write direction on
 * either mnemonic).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 117th
 * consecutive Release. WITH THIS PAIR, SUB's own PC-Relative
 * Displacement mechanism is 100% COMPLETE - all three sizes, its own
 * ONLY direction - the EIGHTH SUB addressing-mode mechanism to reach
 * full completion. See
 * releases/R0118_CPU_Sub_PC_Relative_Displacement_Byte_Word/specs/sub_pcdi_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_B_PCDI_DN_MATCH ((uint16_t)0x903Au)
#define AM_CPU_OPCODE_SUB_W_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_W_PCDI_DN_MATCH ((uint16_t)0x907Au)

/*
 * SUB.L (d8,PC,Xn),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the NINTH SUB addressing-mode mechanism - Program Counter
 * Indirect with Index (8-Bit Displacement), MC68000 mode 111 with
 * register-field sub-selector `011` (distinct from PC-relative
 * Displacement's own `010`). Mirrors ADD's own R0083 establishment
 * pattern (itself mirroring MOVE's own R0055). Established first (and,
 * per real MC68000 hardware, ONLY - see below) at `.L` size, read
 * direction.
 *
 * Same MASK shape as R0117 (`0xF1FF`) - only the MATCH's own low 3
 * bits change to `011`. `AM_CPU_OPCODE_SUB_L_PCIX_DN_MATCH = 0x90BB`
 * (from R0117's own `0x90BA`, the same sub-mode-increments-by-1
 * arithmetic already confirmed across the MOVE/ADD mnemonic
 * boundaries and reused here at SUB's own). Verified via direct bit
 * construction and cross-checked against the cached Musashi
 * opcode-table source (the general `sub 32 er .` catch-all row,
 * allowed-ea legend `A+-DXWLdxI` - the lowercase `x` letter confirms
 * PC-relative indexed as a legal source class).
 *
 * *** THE BASE VALUE, reused directly from R0117's own finding
 * (itself reused from ADD's own R0081/MOVE's own R0053): the base is
 * `cpu->pc + 2`, IDENTICAL to R0117's own PC-relative Displacement
 * base. Reused unchanged here rather than re-derived, since this is a
 * property of PC-relative addressing in general, not specific to
 * Displacement vs. Indexed.
 *
 * *** THE INDEX DECODE, reused directly from R0105's own Indexed
 * formula: effective address = (cpu->pc + 2) + Xn(sign-extended per
 * its own W/L bit) + sign-extend(8-bit displacement) - R0105's own
 * three-term sum, reapplied unchanged, with `cpu->pc + 2` substituted
 * for `read_address_register(cpu, reg_an)` as the BASE.
 * `read_address_register` is NOT called for the base (the base is the
 * program counter), but IS still called for the INDEX role, exactly
 * as R0105's own handler already does - the first SUB mechanism to
 * combine "no register base" with "a real register index" in one
 * handler.
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
 * CONSTRUCTION, INDEPENDENTLY RE-CONFIRMED FOR SUB (not merely assumed
 * from ADD's own R0083/MOVE's own R0055 finding): direct inspection
 * of the cached Musashi source's own `sub 32 re .` row shows allowed-ea
 * legend `A+-DXWL...` - the lowercase `d`/`x`/`I` letters are ABSENT,
 * confirming PC-relative indexed is NOT a legal destination class for
 * SUB, exactly mirroring ADD's own R0083/R0117's own finding. Every
 * SUB addressing-mode mechanism reached so far except PC-relative
 * Displacement (R0117-R0118) received a write-direction mirror
 * Release; this mechanism is the SECOND to permanently break that
 * pattern.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word), identical to R0105's own Indexed `.L` form and R0117's own
 * PC-relative Displacement `.L` form.
 *
 * A7 ALIASING: NOT APPLICABLE to the BASE (there is no base register
 * at all, same reason as R0117), but the INDEX register role - reused
 * from R0105 - CAN be A7, exactly as R0105's own dedicated A7-as-index
 * tests already establish; this transfers unchanged because the index
 * decode itself is unchanged.
 *
 * Two sequential fallible Memory reads (extension word, then effective
 * address), reapplying R0105's/R0117's own two-step-fallible-read
 * discipline unchanged.
 *
 * CCR: IDENTICAL formula to R0087's own plain-indirect finding.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/absolute-long/pcdi/Dn,Dn rows
 * (different ea-mode, sub-mode, or opmode).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 118th
 * consecutive Release. ADR-0005/ADR-0007 unaffected - combining
 * R0105's own index-decode machinery with R0117's own program-
 * counter-as-base machinery is a data-flow-level composition of two
 * ALREADY-PROVEN mechanisms, not a new subsystem relationship or
 * dispatch shape. See
 * releases/R0119_CPU_Sub_PC_Relative_Indexed/specs/sub_pcix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_L_PCIX_DN_MATCH ((uint16_t)0x90BBu)

/*
 * SUB.B/W (d8,PC,Xn),Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): PC-relative Indexed's own byte/word wave for the
 * read direction - the ONLY remaining wave for this mechanism, since
 * it has no write direction to wave either (real hardware forbids
 * PC-relative destinations for any instruction, independently
 * re-confirmed for SUB at R0117/R0119). Mirrors R0089's/R0092's/
 * R0097's/R0101's/R0107's/R0111's/R0115's own analogous byte/word
 * waves for the prior mechanisms' own read directions, and ADD's own
 * R0084 establishment pattern at this same mechanism.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0119), ea-mode/sub-mode stay
 * `111`/`011`. `AM_CPU_OPCODE_SUB_B_PCIX_DN_MATCH = 0x903B` (from
 * R0119's own `0x90BB`, subtracting the `010` opmode's own `0x80`
 * contribution). `AM_CPU_OPCODE_SUB_W_PCIX_DN_MATCH = 0x907B` (word's
 * own `001` contributes `0x40`). Verified via direct bit construction,
 * cross-checked against ADD's own identical opmode-substitution step
 * at this same mechanism (`AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH =
 * 0xD03B`, `AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH = 0xD07B`) and the
 * cached Musashi opcode-table source (the general `sub 8/16 er .`
 * catch-all rows, allowed-ea legend includes lowercase `x` for
 * PC-relative indexed at both sizes too - independently re-checked
 * here, not assumed from the `.L`-size R0119 finding).
 *
 * Base and index-decode formulas unchanged from R0119's own `.L`
 * finding: `(cpu->pc + 2) + index(sign-extended per its own W/L bit) +
 * sign-extend(8-bit displacement)`. No `read_address_register` call
 * for the base; still called for the INDEX role.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down.
 *
 * CCR: R0014's own SUB.B/W formula reused unchanged, re-confirmed via
 * a representative overflow quadrant per size.
 *
 * PC advancement: pc += 4 at every size, identical to R0119's own `.L`
 * finding.
 *
 * TWO fallible Memory operations per size (extension word, then the
 * effective-address read) - identical shape to R0119's own `.L`-size
 * finding.
 *
 * A7 aliasing: NOT APPLICABLE to the BASE at either size (same reason
 * as R0119), but APPLICABLE to the INDEX register role - reused from
 * R0105/R0119 - CAN be A7, re-confirmed for both narrow sizes via
 * dedicated tests in both privilege modes.
 *
 * No adjacency hazard: re-confirmed against SUBA (different opmode)
 * and SUB's own plain-indirect/postincrement/predecrement/
 * displacement/indexed/absolute-short/absolute-long/pcdi/pcix-`.L`/
 * Dn,Dn rows (different ea-mode, sub-mode, or opmode).
 *
 * RELEASE GRANULARITY: unlike every prior SUB mechanism with a write
 * direction, this mechanism has no write direction to split against -
 * byte and word are bundled into ONE Release, mirroring ADD's own
 * R0084 (the identical situation at the identical mechanism) and
 * SUB's own R0118 precedent (the identical situation at the sibling
 * PC-relative mechanism).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 119th
 * consecutive Release. WITH THIS PAIR, SUB's own PC-Relative Indexed
 * mechanism is 100% COMPLETE - all three sizes, its own ONLY
 * direction - the NINTH SUB addressing-mode mechanism to reach full
 * completion. See
 * releases/R0120_CPU_Sub_PC_Relative_Indexed_Byte_Word/specs/sub_pcix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_B_PCIX_DN_MATCH ((uint16_t)0x903Bu)
#define AM_CPU_OPCODE_SUB_W_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_W_PCIX_DN_MATCH ((uint16_t)0x907Bu)

/*
 * SUB.L #imm,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the TENTH AND FINAL SUB addressing-mode mechanism -
 * Immediate, MC68000 mode 111 with register-field sub-selector `100`.
 * Mirrors ADD's own R0085 establishment pattern (itself mirroring
 * MOVE's own R0057). Establishes the mechanism first (and, per real
 * MC68000 hardware, ONLY - see below) at `.L` size, read direction.
 *
 * Same MASK shape as R0119 (`0xF1FF`) - only the MATCH's own low 3
 * bits change to `100`. `AM_CPU_OPCODE_SUB_L_IMM_DN_MATCH = 0x90BC`
 * (from R0119's own `0x90BB`, continuing the sub-mode-increments-by-1
 * arithmetic already confirmed across FIVE successive steps at the
 * MOVE/ADD mnemonic boundaries, now a SIXTH at SUB's own). Verified
 * via direct bit construction and cross-checked against the cached
 * Musashi opcode-table source (the general `sub 32 er .` catch-all
 * row, allowed-ea legend `A+-DXWLdxI` - the uppercase `I` letter
 * confirms immediate as a legal source class; unlike every prior
 * mode-111 sub-form, there is no dedicated named Musashi row for
 * immediate at all, since the general catch-all row already covers
 * it).
 *
 * *** THE KEY NEW FACT, reused directly from ADD's own R0085/MOVE's
 * own R0057 finding: immediate operands are NOT fetched via any
 * effective-address computation at all - the extension word(s)
 * themselves ARE the operand's own value, not an address to
 * dereference. This is the FIRST SUB addressing-mode handler with
 * only ONE fallible Memory operation total (the value read itself),
 * rather than the extension-word-read-then-effective-address-read
 * shape every prior SUB mode-111 sub-form has required.
 *
 * A single `am_memory_read32` call at `cpu->pc + 2` reads the full
 * 32-bit immediate value directly - reusing R0113's own already-
 * verified big-endian byte order, mirroring Absolute Long's own shape
 * exactly (though there the 32-bit value read was an ADDRESS to
 * dereference; here it directly IS the value).
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY CONSTRUCTION - for a
 * GENUINELY DIFFERENT REASON than either PC-relative mechanism
 * (R0117/R0119), INDEPENDENTLY RE-CONFIRMED FOR SUB (not merely
 * assumed from ADD/MOVE's own finding): an immediate value has no
 * address at all to write back to - the concept of "SUB.L Dn,#imm" is
 * not merely forbidden by hardware convention (the way PC-relative
 * destinations are), it is not even semantically well-formed (there
 * is nothing to be an lvalue). Confirmed via direct inspection of the
 * cached Musashi source: the `sub 32 re .` row's own allowed-ea legend
 * (`A+-DXWL...`) has no uppercase `I` letter either - immediate is
 * exclusively a source-side concept for SUB too.
 *
 * PC advancement: pc += 6 (opcode word + two 16-bit immediate
 * extension words), identical to Absolute Long's own R0113
 * advancement amount, for an unrelated reason (there the two words
 * formed an address; here they form the value itself).
 *
 * A7 ALIASING: NOT APPLICABLE, for a genuinely THIRD distinct reason in
 * SUB's own history (after Absolute's "no register operand of any
 * kind" and PC-relative's "base is the program counter"): there is no
 * register operand of ANY role whatsoever, not even an index - the
 * extension words themselves ARE the value.
 *
 * ONE fallible Memory operation only (the 32-bit immediate read) - no
 * "effective address read failure" test category applies here, a
 * genuinely new test-suite shape distinct from every prior SUB
 * addressing mode's own two-plus-fallible-operation shape.
 *
 * No adjacency hazard, and SUB's own FIRST TEN-sibling non-collision
 * proof: re-confirmed against SUBA (different opmode) and SUB's own
 * plain-indirect/postincrement/predecrement/displacement/indexed/
 * absolute-short/absolute-long/pcdi/pcix/Dn,Dn rows (different
 * ea-mode, sub-mode, or opmode) - the final and largest non-collision
 * proof SUB's own addressing-mode surface will ever require.
 *
 * CCR: IDENTICAL formula to R0087's own plain-indirect finding.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 120th
 * consecutive Release, despite the genuinely new single-fallible-
 * operation handler shape. ADR-0005 is unaffected - `am_memory_read32`
 * is reused entirely unchanged; ADR-0005's own CPU-Memory interaction
 * contract never mandated a minimum operation count per handler.
 * ADR-0007 is unaffected - one more row, decoded exactly like every
 * other row. WITH THIS RELEASE, SUB's own addressing-mode coverage is
 * complete at `.L` size for ALL TEN mechanisms - only the byte/word
 * Immediate wave remains before SUB's own addressing-mode surface is
 * 100% closed. See
 * releases/R0121_CPU_Sub_Immediate/specs/sub_imm_dn_semantics.md.
 */
#define AM_CPU_OPCODE_SUB_L_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_L_IMM_DN_MATCH ((uint16_t)0x90BCu)

/*
 * SUB.B #imm,Dn / SUB.W #imm,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): R0121's own byte/word second wave for the (only)
 * read direction. Since Immediate addressing has no write direction
 * at all (independently confirmed for SUB at R0121), completing this
 * Release closes SUB's own ENTIRE addressing-mode surface - all ten
 * mechanisms, at every size they support.
 *
 * Same MASK shape as R0121 (`0xF1FF`) - only the opmode field
 * substitution changes (byte=`000`, word=`001`, vs. `.L`'s own
 * `010`), applying the same `0x40`-per-opmode-step arithmetic already
 * confirmed at three prior structurally different ea-modes for SUB
 * (plain indirect R0089, Absolute Short R0111, Absolute Long R0115).
 * `AM_CPU_OPCODE_SUB_B_IMM_DN_MATCH = 0x903C`,
 * `AM_CPU_OPCODE_SUB_W_IMM_DN_MATCH = 0x907C` (both from R0121's own
 * `0x90BC`, subtracting `0x80`/`0x40` respectively) - cross-checked
 * against ADD's own identical byte/word Immediate finding (R0086),
 * which uses the identical low-order `0x03C`-shaped MATCH tail
 * confirming sub-mode `100`.
 *
 * *** THE KEY FACT, re-verified fresh against ADD's own R0086 doc
 * comment and Musashi's own `m68ki_read_imm_8` (not assumed to carry
 * over merely because both are Immediate mechanisms): a byte-sized
 * immediate is read as a FULL 16-bit extension word via
 * `am_memory_read16`, then masked to its own low 8 bits - NOT a
 * direct `am_memory_read8` call, since Immediate addressing has no
 * effective address at all and real MC68000 hardware always fetches
 * extension words at full 16-bit width, never as a standalone byte.
 * This is a genuine departure from every OTHER byte-sized SUB handler
 * in this project (R0089/R0092/R0097/R0101/R0107/R0111/R0115), all of
 * which call `am_memory_read8` directly at a computed effective
 * address - confirmed as the ONE genuinely new mechanism-specific
 * fact this byte-sized wave introduces, reusing ADD's own R0086
 * finding directly per the "reuse across mnemonic boundary" pattern.
 *
 * The WORD form needs no such adjustment: `am_memory_read16` reads
 * the full 16-bit value directly, exactly as R0121's own `.L` form
 * reads its own 32-bit value directly.
 *
 * PC advancement: pc += 4 for BOTH sizes (opcode word + one 16-bit
 * immediate extension word) - re-confirmed fresh, not assumed from
 * R0121's own `.L`-size `pc += 6` (two extension words), matching
 * ADD's own R0086 finding exactly.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as R0121 -
 * no register operand of any role whatsoever, re-confirmed at these
 * narrower sizes.
 *
 * ONE fallible Memory operation only, at each size - re-confirmed
 * fresh: the "effective address read failure" test category still
 * does not apply, since there is still no effective address at either
 * size.
 *
 * No adjacency hazard, and the project's FINAL non-collision proof for
 * SUB's own addressing-mode surface, against the byte/word-READ
 * sibling set: source-mode-111/register-100 is distinct from every
 * other mode-111 sub-form's own byte/word rows (Absolute Short R0111,
 * Absolute Long R0115, PC-relative Displacement R0118, PC-relative
 * Indexed R0120), every mode-2-through-6 byte/word row, and Dn,Dn/
 * SUBA - the last non-collision proof SUB's own addressing-mode
 * surface will ever require.
 *
 * CCR: identical shape to SUB.B/W (An),Dn (R0089): N/Z data-dependent
 * from the narrow result, V/C computed from the narrow-width
 * borrow/overflow formula, X mirrors C.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5, despite the
 * genuinely new byte-read-width fact - the 121st consecutive Release
 * reaching this determination. Reading a 16-bit word and masking it
 * (rather than reading an 8-bit value directly) is instruction
 * semantics specific to how real MC68000 hardware fetches extension
 * words, not a new CPU-Memory interaction shape (ADR-0005, still just
 * `am_memory_read16`) or dispatch mechanism (ADR-0007, still one more
 * linearly-scanned row). WITH THIS RELEASE, SUB'S OWN ADDRESSING-MODE
 * SURFACE IS 100% COMPLETE - all ten mechanisms, every size each
 * supports. See
 * releases/R0122_CPU_Sub_Immediate_Byte_Word/specs/sub_imm_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUB_B_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_B_IMM_DN_MATCH ((uint16_t)0x903Cu)
#define AM_CPU_OPCODE_SUB_W_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUB_W_IMM_DN_MATCH ((uint16_t)0x907Cu)

/*
 * CMP.L Dn,Dn (Motorola MC68000 Family Programmer's Reference Manual):
 * same structural family as SUB.L above - top nibble 1011 instead of
 * 1001, opmode 010 (bits 8-6) selects "long size, Dn - <ea>", effective
 * address fixed at mode 000 (Dn direct). Same tightest-wildcard mask
 * shape.
 *
 *   CMP.L Dn,Dn: 1011 DDD 010 000 SSS
 *
 * Verified: CMP.L D0,D1 = 0xB280 (0xB280 & 0xF1F8 == 0xB080).
 *
 * Unlike ADD.L/SUB.L, which each needed only one "no adjacency hazard"
 * argument, CMP needs two distinct ones: CMPA (address-register
 * destination, different mnemonic) lives at opmode 011/111, same
 * argument as ADDA/SUBA. CMPM (memory-to-memory compare) is NOT a
 * "reversed-direction" form the way ADD/SUB's opmode 100-110 are -
 * CMPM has no general reversed form at all, and REQUIRES both operands
 * to use address-register-indirect-with-postincrement addressing
 * (mode 001), never mode 000. Since this match fixes <ea> mode at
 * 000, CMPM's real encoding can never collide here regardless of
 * which opmode value it occupies - a stronger non-hazard argument
 * than ADD/SUB needed. Confirmed by dedicated regression tests in
 * tests/machine/test_cpu_cmp.c. See
 * releases/R0012_CPU_Cmp_Long/specs/cmp_semantics.md.
 *
 * This is the project's first instruction that computes a result
 * purely to set flags and NEVER STORES it anywhere - every prior
 * instruction (back to MOVEQ, R0005) wrote to at least one register.
 * V/C formulas are reused verbatim from SUB.L's (same underlying
 * subtraction: (a^b)&(a^result)&0x80000000 for V, a<b for C) -
 * re-verified independently this Release rather than trusted by
 * inheritance. X is explicitly NOT affected - unlike SUB.L, which
 * sets X identically to C. Confirmed via the same direct-source fetch
 * used during R0011 planning: "Except for the Extend flag, the flags
 * are set as if the source operand were subtracted from the
 * destination."
 */
#define AM_CPU_OPCODE_CMP_L_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_L_DN_DN_MATCH ((uint16_t)0xB080u)

/*
 * CMP.B Dn,Dn, CMP.W Dn,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): same CMP encoding family as CMP.L above - only
 * the opmode field (bits 8-6) differs: 000=byte, 001=word (010=long,
 * already used by CMP_L). Both fix the effective-address field at
 * mode 000 (Dn direct), identical mask shape to CMP.L's.
 *
 *   CMP.B Dn,Dn: 1011 DDD 000 000 SSS
 *   CMP.W Dn,Dn: 1011 DDD 001 000 SSS
 *
 * Verified: CMP.B D0,D1 = 0xB200 (0xB200 & 0xF1F8 == 0xB000).
 * CMP.W D0,D1 = 0xB240 (0xB240 & 0xF1F8 == 0xB040).
 *
 * No adjacency hazard from CMPA: no byte form exists at all (address
 * registers cannot hold bytes); its word form lives at opmode 011,
 * not 000/001. No adjacency hazard from CMPM either - same structural
 * argument CMP.L already established (CMPM requires postincrement
 * addressing, mode 001, never reachable through this match regardless
 * of size), reused directly rather than re-derived.
 *
 * These exact opcodes (0xB000/0xB040, dst=src=D0) were R0012's own
 * "not yet implemented" misdecode-regression opcodes in
 * tests/machine/test_cpu_cmp.c - now real, legal CMP.B D0,D0 / CMP.W
 * D0,D0 encodings. The sharpest version of this pattern yet (also
 * seen in R0013/ADD.B-W and R0014/SUB.B-W): D0 compared to itself is
 * always equal (Z set) and - CMP's own defining property (R0012) -
 * NOTHING is ever modified, not even to a computed value the way
 * SUB.B/W's always-zero case still involved a write.
 *
 * Combines four idioms: partial-width READ of both operands (no write
 * at all, since CMP never stores - simpler than ADD/SUB's read-AND-
 * write shape), widen-for-flags-only N/Z, real narrow-width V/C
 * computation (SUB.B/W's formulas, R0014), and the never-stores/
 * X-unaffected properties CMP.L established (R0012) - re-verified at
 * narrow width here, not assumed to carry over automatically. See
 * releases/R0015_CPU_Cmp_Byte_Word/specs/cmp_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CMP_B_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_B_DN_DN_MATCH ((uint16_t)0xB000u)
#define AM_CPU_OPCODE_CMP_W_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_W_DN_DN_MATCH ((uint16_t)0xB040u)

/*
 * CMP.L (An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the FIRST of CMP's own ten addressing-mode mechanisms,
 * mirroring ADD's own R0059/SUB's own R0087 establishment pattern.
 * Same `0xF1F8` MASK shape and mode-2-6 `+0x10` step from Dn,Dn's own
 * MATCH (0xB080 -> 0xB090) already confirmed at every prior mnemonic
 * this milestone.
 *
 * *** THE KEY STRUCTURAL FACT, independently re-verified via direct
 * inspection of the cached Musashi opcode-table source
 * (`m68k_in.c`) rather than assumed from ADD's/SUB's own history:
 * CMP HAS NO WRITE DIRECTION AT ANY MECHANISM, EVER ***. Every
 * `M68KMAKE_OP(cmp, ...)` row uses direction `.` (compute into flags
 * only); there is no `re` row for CMP at any size, unlike AND/OR
 * (confirmed read-modify-write, `<ea> = <ea> AND/OR Dn`) and ADD/SUB
 * (confirmed read-modify-write on their own `<ea> = <ea> +/- Dn`
 * forms). This is a permanent, structural property of CMP's own
 * opcode encoding, not a per-mechanism finding to re-confirm each
 * time: CMP's own addressing-mode surface will therefore need ONLY
 * ONE Release per mechanism at each size grouping (no write-direction
 * counterpart ever), roughly half of ADD's/SUB's own total Release
 * count for the equivalent coverage.
 *
 * `handle_cmp_l_ai_dn` reuses SUB's own R0087 handler shape exactly -
 * same `read_address_register`/`am_memory_read32` call, same V/C
 * formula - with CMP's own two defining differences, both already
 * established by `handle_cmp_l_dn_dn` (R0012) and re-confirmed
 * unchanged here: the computed result is NEVER STORED anywhere (not
 * to Dn, not to memory - CMP's defining "compute but discard" shape),
 * and X is NEVER TOUCHED (CMP does not mirror C into X the way SUB
 * does - confirmed directly in Musashi's own `cmp, 32, ., .` handler
 * body, which sets only N/Z/V/C). A7 aliasing IS applicable to the
 * source address register (`read_address_register` reused unchanged
 * from SUB's own R0087 finding - an addressing-mode-level fact, safe
 * to reuse across mnemonic boundaries). `pc += 2` (no extension
 * words - Address Register Indirect has none). No new ADR (the
 * dispatch mechanism and CPU-Memory interaction are both unchanged).
 * See releases/R0124_CPU_Cmp_Address_Register_Indirect/specs/cmp_ai_dn_semantics.md.
 */
#define AM_CPU_OPCODE_CMP_L_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_L_AI_DN_MATCH ((uint16_t)0xB090u)

/*
 * CMP.B (An),Dn, CMP.W (An),Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own byte/word wave,
 * CMP's own only direction at this mechanism, mirroring ADD's own
 * R0061/SUB's own R0089 read-direction pattern. Same `0xF1F8` MASK
 * shape as R0124; `MATCH = 0xB010` (byte, from CMP.B Dn,Dn's own
 * `0xB000`) and `MATCH = 0xB050` (word, from CMP.W Dn,Dn's own
 * `0xB040`), the established `+0x10` mode-2-6 step from mode 000 to
 * mode 010, applied at each narrow opmode.
 *
 * *** RELEASE GRANULARITY: unlike ADD/SUB, where bundling byte and
 * word into one Release (no write direction to split against) was a
 * release-granularity CHOICE reused from precedent, for CMP it is a
 * STRUCTURAL GUARANTEE - CMP has no write direction at ANY mechanism,
 * ever (confirmed via direct Musashi inspection at R0124's own Gate
 * 0), so there is never a write-direction Release to split against for
 * any future CMP mechanism either. ***
 *
 * `handle_cmp_b_ai_dn`/`handle_cmp_w_ai_dn` combine SUB's own R0089
 * narrow-read address-computation shape (`read_address_register` +
 * `am_memory_read8`/`read16`) with CMP's own compute-but-never-store,
 * X-never-touched CCR shape (R0012/R0015/R0124). A7 aliasing
 * APPLICABLE to the source at both sizes, reused from R0124's own
 * finding. `pc += 2` at both sizes (no extension word). No new ADR.
 * See releases/R0125_CPU_Cmp_Address_Register_Indirect_Byte_Word/specs/cmp_ai_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CMP_B_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_B_AI_DN_MATCH ((uint16_t)0xB010u)
#define AM_CPU_OPCODE_CMP_W_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_W_AI_DN_MATCH ((uint16_t)0xB050u)

/*
 * CMP.L (An)+,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): CMP's own SECOND addressing-mode mechanism, Postincrement,
 * mirroring ADD's own R0063/SUB's own R0091 establishment pattern.
 * Same `0xF1F8` MASK shape as R0124/R0125; `MATCH = 0xB098` (from
 * R0124's own `0xB090`, the established `+0x08` mode step from `010`
 * to `011`, already confirmed identically at ADD's own R0059->R0063
 * `0xD090`->`0xD098` and SUB's own R0087->R0091 `0x9090`->`0x9098`).
 *
 * *** TWO INDEPENDENT QUESTIONS, NOT ONE ***: CMP's own "compute but
 * never store" property applies ONLY to the comparison result itself
 * (never written to Dn, never written to memory) - it does NOT apply
 * to Postincrement's own address-register side effect. `An` IS
 * incremented by 4 after the read, unconditionally, exactly as every
 * prior mnemonic's own Postincrement finding (MOVE/ADD/SUB) - reused
 * unchanged, an addressing-mode-level fact safe to reuse across
 * mnemonic boundaries. If the read itself fails, `An` is NOT
 * incremented (the failure happens before the side effect, same
 * ordering as every prior mnemonic).
 *
 * CCR reuses CMP.L (An),Dn's own R0124 formula unchanged (compute-for-
 * flags-only, X never touched). A7 aliasing applicable to the source.
 * ONE fallible operation (the read itself). `pc += 2` (no extension
 * word). No new ADR.
 * See releases/R0126_CPU_Cmp_Postincrement/specs/cmp_pi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_CMP_L_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_L_PI_DN_MATCH ((uint16_t)0xB098u)

/*
 * CMP.B (An)+,Dn, CMP.W (An)+,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): Postincrement's own byte/word wave, CMP's own
 * only direction at this mechanism, mirroring ADD's own R0065/SUB's
 * own R0092 read-direction pattern. Same `0xF1F8` MASK shape as
 * R0126; `MATCH = 0xB018` (byte, from CMP.B (An),Dn's own `0xB010`)
 * and `MATCH = 0xB058` (word, from CMP.W (An),Dn's own `0xB050`), the
 * established `+0x08` mode step from `010` to `011`.
 *
 * `handle_cmp_b_pi_dn`/`handle_cmp_w_pi_dn` combine SUB's own R0092
 * narrow-read Postincrement address-computation shape with CMP's own
 * compute-but-never-store, X-never-touched CCR shape. The
 * increment-amount-by-size rule is reused unchanged: byte uses
 * `postincrement_byte_amount()` (the established A7 exception - `+2`
 * instead of `+1` for stack alignment when `reg_src_an=7`), word uses
 * a flat `+2` (already even, no A7 exception needed). Bundled into
 * ONE Release as CMP's own structural guarantee (no write direction
 * to split against, at any mechanism, ever). No new ADR.
 * See releases/R0127_CPU_Cmp_Postincrement_Byte_Word/specs/cmp_pi_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CMP_B_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_B_PI_DN_MATCH ((uint16_t)0xB018u)
#define AM_CPU_OPCODE_CMP_W_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_W_PI_DN_MATCH ((uint16_t)0xB058u)

/*
 * CMP.L -(An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): CMP's own THIRD addressing-mode mechanism, Predecrement,
 * mirroring ADD's own R0066/SUB's own R0095 establishment pattern.
 * Same `0xF1F8` MASK shape as R0124/R0126; `MATCH = 0xB0A0` (from
 * R0126's own `0xB098`, the established `+0x08` mode step from `011`
 * to `100`, already confirmed identically at ADD's own R0063->R0066
 * `0xD098`->`0xD0A0` and SUB's own R0091->R0095 `0x9098`->`0x90A0`).
 *
 * *** ORDERING, reused unchanged from SUB's own R0095 finding ***:
 * the NEW (decremented) address is computed first, into a local
 * variable - `An` is NOT written yet. The read happens AT that
 * decremented address. Only if the read SUCCEEDS is the decremented
 * address committed to `An`. If the read fails, `An` is left
 * completely untouched (the same failure-rolls-back-everything
 * semantics as every other fallible operation in this project, not a
 * "decrement always happens, value just doesn't get used" shape).
 *
 * CCR reuses CMP.L (An),Dn's own R0124 formula unchanged (compute-for-
 * flags-only, X never touched). Decrement amount `-4` at `.L` size (no
 * A7 exception needed - the exception only matters at byte size,
 * deferred to CMP's own future byte/word Predecrement wave). A7
 * aliasing applicable to the source. ONE fallible operation. `pc += 2`.
 * No new ADR.
 * See releases/R0128_CPU_Cmp_Predecrement/specs/cmp_pd_dn_semantics.md.
 */
#define AM_CPU_OPCODE_CMP_L_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_L_PD_DN_MATCH ((uint16_t)0xB0A0u)

/*
 * CMP.B -(An),Dn, CMP.W -(An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Predecrement's own byte/word wave,
 * CMP's own only direction at this mechanism, mirroring ADD's own
 * R0067-R0068/SUB's own R0097 read-direction pattern. Same `0xF1F8`
 * MASK shape as R0128; `MATCH = 0xB020` (byte, from CMP.B -(An),Dn's
 * own opmode-000 step) and `MATCH = 0xB060` (word, opmode-001 step),
 * the established `-0x80`/`-0x40` opmode-weight step from R0128's own
 * `0xB0A0`.
 *
 * `handle_cmp_b_pd_dn`/`handle_cmp_w_pd_dn` combine SUB's own R0097
 * narrow-read Predecrement address-computation shape (decrement
 * computed first, `An` write committed only on a successful read) with
 * CMP's own compute-but-never-store, X-never-touched CCR shape. The
 * decrement-amount-by-size rule is reused unchanged: byte uses
 * `predecrement_byte_amount()` (the established A7 exception - `-2`
 * instead of `-1` for stack alignment when `reg_src_an=7`), word uses
 * a flat `-2` (already even, no A7 exception needed). Bundled into ONE
 * Release as CMP's own structural guarantee. No new ADR.
 * See releases/R0129_CPU_Cmp_Predecrement_Byte_Word/specs/cmp_pd_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CMP_B_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_B_PD_DN_MATCH ((uint16_t)0xB020u)
#define AM_CPU_OPCODE_CMP_W_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_W_PD_DN_MATCH ((uint16_t)0xB060u)

/*
 * CMP.L (d16,An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): CMP's own FOURTH addressing-mode mechanism, Displacement,
 * mirroring ADD's own R0069/SUB's own R0099 establishment pattern.
 * Same `0xF1F8` MASK shape; only the ea-mode field changes, from `010`
 * (Address Register Indirect, R0124) to `101` (Displacement).
 * `MATCH = 0xB0A8` (from `0xB090`, the identical `+0x18` ea-mode step
 * ADD's own R0069/SUB's own R0099 both used).
 *
 * *** THE FIRST CMP MECHANISM WITH AN EXTENSION WORD ***: every CMP
 * `<ea>` mechanism so far (Address Register Indirect, Postincrement,
 * Predecrement) has had NO extension word. Displacement introduces a
 * 16-bit signed extension word (the displacement itself) fetched at
 * `pc+2`, immediately following the opcode word - `pc` advances by 4
 * instead of 2 for the first time in CMP's own `<ea>` history.
 *
 * EFFECTIVE ADDRESS: reused UNCHANGED from MOVE's own R0037/ADD's own
 * R0069/SUB's own R0099 formula - `read_address_register(cpu, reg_an)
 * + sign_extend(displacement)`, with the displacement fetched via
 * `am_memory_read16` at `cpu->pc + 2` BEFORE the base is read.
 *
 * TWO fallible Memory operations (the extension-word read AND the
 * effective-address read) - a genuinely new failure shape for CMP
 * (every prior mechanism had exactly one). On EITHER failure, `cpu` is
 * left completely unmodified and `pc` is NOT advanced.
 *
 * CCR reuses CMP.L (An),Dn's own R0124 formula unchanged
 * (compute-for-flags-only, X never touched) - re-confirmed that an
 * extension-word-derived effective address changes nothing about how
 * the fetched value composes with CMP's own comparison.
 *
 * No A7 exception: Displacement addressing has no auto-modify side
 * effect at all. `pc += 4`. No new ADR.
 * See releases/R0130_CPU_Cmp_Displacement/specs/cmp_di_dn_semantics.md.
 */
#define AM_CPU_OPCODE_CMP_L_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_L_DI_DN_MATCH ((uint16_t)0xB0A8u)

/*
 * CMP.B (d16,An),Dn, CMP.W (d16,An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Displacement's own byte/word wave,
 * CMP's own only direction at this mechanism, mirroring ADD's own
 * R0071/SUB's own R0101 read-direction pattern. Same `0xF1F8` MASK
 * shape as R0130; `MATCH = 0xB028` (byte, from `0xB0A8` minus the
 * `010` opmode's own `0x80` contribution) and `MATCH = 0xB068` (word,
 * minus `0x40`).
 *
 * `handle_cmp_b_di_dn`/`handle_cmp_w_di_dn` combine SUB's own R0101
 * narrow-read Displacement address-computation shape (extension-word-
 * first ordering, sign extension, TWO fallible reads) with CMP's own
 * compute-but-never-store, X-never-touched CCR shape. No A7 exception
 * (Displacement has no auto-modify side effect at either size).
 * Bundled into ONE Release as CMP's own structural guarantee. `pc +=
 * 4` at both sizes. No new ADR.
 * See releases/R0131_CPU_Cmp_Displacement_Byte_Word/specs/cmp_di_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CMP_B_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_B_DI_DN_MATCH ((uint16_t)0xB028u)
#define AM_CPU_OPCODE_CMP_W_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_W_DI_DN_MATCH ((uint16_t)0xB068u)

/*
 * CMP.L (d8,An,Xn),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): CMP's own FIFTH addressing-mode mechanism, Indexed,
 * mirroring ADD's own R0072/SUB's own R0105 establishment pattern.
 * Same `0xF1F8` MASK shape; only the ea-mode field changes, from `101`
 * (Displacement, R0130) to `110` (Indexed). `MATCH = 0xB0B0` (from
 * `0xB0A8`, the established `+0x08` ea-mode step ADD's own
 * R0069->R0072/SUB's own R0099->R0105 both used).
 *
 * BRIEF EXTENSION-WORD INDEX-DECODE FORMULA: reused UNCHANGED from
 * MOVE's own R0041/ADD's own R0072/SUB's own R0105 finding - bit 15 of
 * the extension word selects index type (0=Dn, 1=An), bits 14-12
 * select the index register number, bit 11 selects index size (0=word
 * sign-extended, 1=long), bits 7-0 are a signed 8-bit displacement.
 * Effective address = base + index(sign-extended per its own size bit)
 * + displacement. `read_address_register` is reused for BOTH the base
 * role AND, when the index type bit selects it, the index role.
 *
 * TWO fallible Memory operations (extension word, effective address) -
 * same shape as R0130's own Displacement finding. CCR reuses CMP.L
 * (An),Dn's own R0124 formula unchanged. A7 aliasing NOT APPLICABLE to
 * the base (no auto-modify) but APPLICABLE to the INDEX role (reused
 * from R0105's own finding - re-confirmed independently, not assumed
 * symmetric with the base). `pc += 4`. No new ADR.
 * See releases/R0132_CPU_Cmp_Indexed/specs/cmp_ix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_CMP_L_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_L_IX_DN_MATCH ((uint16_t)0xB0B0u)

/*
 * CMP.B (d8,An,Xn),Dn, CMP.W (d8,An,Xn),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Indexed's own byte/word wave, CMP's
 * own only direction at this mechanism, mirroring ADD's own R0074/
 * SUB's own R0107 read-direction pattern. Same `0xF1F8` MASK shape as
 * R0132; `MATCH = 0xB030` (byte, from `0xB0B0` minus the `010`
 * opmode's own `0x80` contribution) and `MATCH = 0xB070` (word, minus
 * `0x40`).
 *
 * `handle_cmp_b_ix_dn`/`handle_cmp_w_ix_dn` combine SUB's own R0107
 * narrow-read Indexed address-computation shape with CMP's own
 * compute-but-never-store, X-never-touched CCR shape. A7 aliasing NOT
 * APPLICABLE to the base, APPLICABLE to the index role at both sizes
 * (reused from R0132's own finding). Bundled into ONE Release as
 * CMP's own structural guarantee. `pc += 4` at both sizes. No new
 * ADR.
 * See releases/R0133_CPU_Cmp_Indexed_Byte_Word/specs/cmp_ix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CMP_B_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_B_IX_DN_MATCH ((uint16_t)0xB030u)
#define AM_CPU_OPCODE_CMP_W_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMP_W_IX_DN_MATCH ((uint16_t)0xB070u)

/*
 * CMP.L (xxx).W,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): CMP's own SIXTH addressing-mode mechanism, Absolute Short,
 * mirroring ADD's own R0075/SUB's own R0109 establishment pattern.
 *
 * UNLIKE every prior CMP mechanism, ea-mode `111` overloads the
 * register field to select the sub-addressing-mode (000=Absolute
 * Short, 001=Absolute Long, 010=PC-relative Displacement, 011=
 * PC-relative Indexed, 100=Immediate) - the MASK must widen to check
 * the FULL 3-bit register field, `0xF1FF` (reused from ADD's own
 * R0075 finding, `AM_CPU_OPCODE_ADD_L_AW_DN_MASK`), not CMP's own
 * `0xF1F8` used at every mechanism so far. `MATCH = 0xB0B8` (from
 * `0xB0B0`, the established `+0x08` ea-mode step, restated with the
 * wider mask).
 *
 * NO BASE REGISTER AT ALL: unlike Address Register Indirect through
 * Indexed, Absolute Short's effective address comes directly from a
 * 16-bit sign-extended extension word - there is no `An` field in
 * this encoding, so the base-role A7-aliasing question is not merely
 * "not applicable" (as at Indexed) but structurally absent.
 *
 * TWO fallible Memory operations (extension word, effective address) -
 * same shape as every prior CMP mechanism using an extension word.
 * CCR reuses CMP.L (An),Dn's own R0124 formula unchanged. `pc += 4`.
 * No new ADR.
 * See releases/R0134_CPU_Cmp_Absolute_Short/specs/cmp_aw_dn_semantics.md.
 */
#define AM_CPU_OPCODE_CMP_L_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_L_AW_DN_MATCH ((uint16_t)0xB0B8u)

/*
 * CMP.B (xxx).W,Dn, CMP.W (xxx).W,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Short's own byte/word wave,
 * CMP's own only direction at this mechanism, mirroring ADD's own
 * R0076/SUB's own R0111-R0112 read-direction pattern. Same `0xF1FF`
 * MASK shape as R0134 (the register field `000` still selects
 * Absolute Short regardless of the opmode field); `MATCH = 0xB038`
 * (byte, from `0xB0B8` minus the `010` opmode's own `0x80`
 * contribution) and `MATCH = 0xB078` (word, minus `0x40`).
 *
 * `handle_cmp_b_aw_dn`/`handle_cmp_w_aw_dn` combine R0134's own
 * sign-extended absolute-address computation shape with CMP's own
 * compute-but-never-store, X-never-touched CCR shape at each width. No
 * base register at all, same as R0134's own finding. Bundled into ONE
 * Release as CMP's own structural guarantee. `pc += 4` at both sizes.
 * No new ADR.
 * See releases/R0135_CPU_Cmp_Absolute_Short_Byte_Word/specs/cmp_aw_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CMP_B_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_B_AW_DN_MATCH ((uint16_t)0xB038u)
#define AM_CPU_OPCODE_CMP_W_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_W_AW_DN_MATCH ((uint16_t)0xB078u)

/*
 * CMP.L (xxx).L,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): CMP's own SEVENTH addressing-mode mechanism, Absolute Long,
 * mirroring ADD's own R0078/SUB's own R0113 establishment pattern.
 *
 * Same `0xF1FF` MASK shape as Absolute Short (the register field
 * selects the sub-addressing-mode); Absolute Long is register-field
 * `001` (vs Absolute Short's own `000`). `MATCH = 0xB0B9` (one more
 * than R0134's own `0xB0B8`, reused from ADD's own R0078 finding:
 * `AM_CPU_OPCODE_ADD_L_AL_DN_MATCH = 0xD0B9`, one more than its own
 * Absolute Short `0xD0B8`).
 *
 * NO SIGN-EXTENSION AT ALL - A GENUINELY NEW FACT: unlike Absolute
 * Short's own 16-bit sign-extended extension word, Absolute Long's
 * extension word IS the full 32-bit effective address directly
 * (confirmed by direct inspection of ADD's own `handle_add_l_al_dn`).
 * `pc` advances by 6 (not 4) - opcode word plus FOUR bytes of absolute
 * address, not two.
 *
 * TWO fallible Memory operations (32-bit address word, effective
 * address) - same TWO-operation shape as every extension-word
 * mechanism so far, but with the first read now 32-bit rather than
 * 16-bit. CCR reuses CMP.L (An),Dn's own R0124 formula unchanged. No
 * base register at all, same as R0134's own finding. No new ADR.
 * See releases/R0136_CPU_Cmp_Absolute_Long/specs/cmp_al_dn_semantics.md.
 */
#define AM_CPU_OPCODE_CMP_L_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_L_AL_DN_MATCH ((uint16_t)0xB0B9u)

/*
 * CMP.B (xxx).L,Dn, CMP.W (xxx).L,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Long's own byte/word wave,
 * CMP's own only direction at this mechanism, mirroring ADD's own
 * R0079-R0080/SUB's own R0115-R0116 read-direction pattern. Same
 * `0xF1FF` MASK shape as R0136 (register field `001` still selects
 * Absolute Long regardless of the opmode field); `MATCH = 0xB039`
 * (byte, from `0xB0B9` minus the `010` opmode's own `0x80`
 * contribution) and `MATCH = 0xB079` (word, minus `0x40`) - reused
 * from ADD's own R0079-R0080 finding (`AM_CPU_OPCODE_ADD_B_AL_DN_MATCH
 * = 0xD039`, `AM_CPU_OPCODE_ADD_W_AL_DN_MATCH = 0xD079`).
 *
 * `handle_cmp_b_al_dn`/`handle_cmp_w_al_dn` combine R0136's own
 * full-32-bit address-computation shape (no sign-extension) with
 * CMP's own compute-but-never-store, X-never-touched CCR shape at
 * each width. No base register at all. `pc += 6` at both sizes.
 * Bundled into ONE Release as CMP's own structural guarantee. No new
 * ADR.
 * See releases/R0137_CPU_Cmp_Absolute_Long_Byte_Word/specs/cmp_al_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CMP_B_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_B_AL_DN_MATCH ((uint16_t)0xB039u)
#define AM_CPU_OPCODE_CMP_W_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_W_AL_DN_MATCH ((uint16_t)0xB079u)

/*
 * CMP.L (d16,PC),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): CMP's own EIGHTH addressing-mode mechanism, PC-relative
 * Displacement, mirroring ADD's own R0081/SUB's own R0117
 * establishment pattern.
 *
 * Same `0xF1FF` MASK shape as Absolute Short/Long; PC-relative
 * Displacement is register-field `010` (one more than Absolute Long's
 * own `001`). `MATCH = 0xB0BA` (one more than R0136's own `0xB0B9`,
 * reused from ADD's own R0081 finding:
 * `AM_CPU_OPCODE_ADD_L_PCDI_DN_MATCH = 0xD0BA`, one more than its own
 * Absolute Long `0xD0B9`).
 *
 * PC-RELATIVE BASE IS THE ADDRESS OF THE EXTENSION WORD ITSELF, NOT
 * THE OPCODE WORD - confirmed by direct inspection of ADD's own
 * `handle_add_l_pcdi_dn`: `base = cpu->pc + 2u`, then
 * `address = base + sign_extend_16(ext_word)`. This is architecturally
 * correct 68000 PC-relative addressing.
 *
 * TWO fallible Memory operations (16-bit extension word, effective
 * address). CCR reuses CMP.L (An),Dn's own R0124 formula unchanged. NO
 * base address register at all (PC is not a general-purpose address
 * register) - and CMP's own ONLY direction at this mechanism, since
 * real hardware has no PC-relative destination form (matching ADD's/
 * SUB's own single-direction PC-relative pattern). No new ADR.
 * See releases/R0138_CPU_Cmp_PC_Relative_Displacement/specs/cmp_pcdi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_CMP_L_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_L_PCDI_DN_MATCH ((uint16_t)0xB0BAu)

/*
 * CMP.B (d16,PC),Dn, CMP.W (d16,PC),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): PC-relative Displacement's own
 * byte/word wave, CMP's own only direction at this mechanism,
 * mirroring ADD's own R0082/SUB's own R0118 read-direction pattern.
 * Same `0xF1FF` MASK shape as R0138 (register field `010` still
 * selects PC-relative Displacement regardless of the opmode field);
 * `MATCH = 0xB03A` (byte, from `0xB0BA` minus the `010` opmode's own
 * `0x80` contribution) and `MATCH = 0xB07A` (word, minus `0x40`) -
 * reused from ADD's own R0082 finding
 * (`AM_CPU_OPCODE_ADD_B_PCDI_DN_MATCH = 0xD03A`,
 * `AM_CPU_OPCODE_ADD_W_PCDI_DN_MATCH = 0xD07A`).
 *
 * `handle_cmp_b_pcdi_dn`/`handle_cmp_w_pcdi_dn` combine R0138's own
 * `pc+2`-base address-computation shape with CMP's own
 * compute-but-never-store, X-never-touched CCR shape at each width.
 * No base address register at all. `pc += 4` at both sizes. Bundled
 * into ONE Release as CMP's own structural guarantee. No new ADR.
 * See releases/R0139_CPU_Cmp_PC_Relative_Displacement_Byte_Word/specs/cmp_pcdi_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CMP_B_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_B_PCDI_DN_MATCH ((uint16_t)0xB03Au)
#define AM_CPU_OPCODE_CMP_W_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_W_PCDI_DN_MATCH ((uint16_t)0xB07Au)

/*
 * CMP.L (d8,PC,Xn),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): CMP's own NINTH addressing-mode mechanism, PC-relative
 * Indexed, mirroring ADD's own R0083/SUB's own R0119 establishment
 * pattern.
 *
 * Same `0xF1FF` MASK shape as PC-relative Displacement; PC-relative
 * Indexed is register-field `011` (one more than PC-relative
 * Displacement's own `010`). `MATCH = 0xB0BB` (one more than R0138's
 * own `0xB0BA`, reused from ADD's own R0083 finding:
 * `AM_CPU_OPCODE_ADD_L_PCIX_DN_MATCH = 0xD0BB`, one more than its own
 * PC-relative Displacement `0xD0BA`).
 *
 * COMBINES TWO PREVIOUSLY-SEPARATE MACHINERY PIECES, confirmed by
 * direct inspection of ADD's own `handle_add_l_pcix_dn`: the SAME
 * brief-extension-word index-decode formula as Indexed (bit 15 index
 * type, bits 14-12 index register, bit 11 index size, bits 7-0 signed
 * 8-bit displacement - from R0132's own finding), but with
 * `base = cpu->pc + 2u` (PC-relative Displacement's own R0138 finding)
 * INSTEAD of an address register base. Neither piece is new; their
 * combination at this one mechanism is.
 *
 * TWO fallible Memory operations (extension word, effective address).
 * CCR reuses CMP.L (An),Dn's own R0124 formula unchanged. NO base
 * address register at all (PC is not general-purpose), but the INDEX
 * role IS applicable (a genuine `An`/`Dn` register) - A7 aliasing
 * applies to the index role only. CMP's own ONLY direction at this
 * mechanism. No new ADR.
 * See releases/R0140_CPU_Cmp_PC_Relative_Indexed/specs/cmp_pcix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_CMP_L_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_L_PCIX_DN_MATCH ((uint16_t)0xB0BBu)

/*
 * CMP.B (d8,PC,Xn),Dn, CMP.W (d8,PC,Xn),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): PC-relative Indexed's own byte/word
 * wave, CMP's own only direction at this mechanism, mirroring ADD's
 * own R0084/SUB's own R0120 read-direction pattern. Same `0xF1FF`
 * MASK shape as R0140 (register field `011` still selects
 * PC-relative Indexed regardless of the opmode field); `MATCH =
 * 0xB03B` (byte, from `0xB0BB` minus the `010` opmode's own `0x80`
 * contribution) and `MATCH = 0xB07B` (word, minus `0x40`) - reused
 * from ADD's own R0084 finding
 * (`AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH = 0xD03B`,
 * `AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH = 0xD07B`).
 *
 * `handle_cmp_b_pcix_dn`/`handle_cmp_w_pcix_dn` combine R0140's own
 * `pc+2`-base index-decode address-computation shape with CMP's own
 * compute-but-never-store, X-never-touched CCR shape at each width.
 * No base address register at all; index role applicable. `pc += 4`
 * at both sizes. Bundled into ONE Release as CMP's own structural
 * guarantee. No new ADR.
 * See releases/R0141_CPU_Cmp_PC_Relative_Indexed_Byte_Word/specs/cmp_pcix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CMP_B_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_B_PCIX_DN_MATCH ((uint16_t)0xB03Bu)
#define AM_CPU_OPCODE_CMP_W_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_W_PCIX_DN_MATCH ((uint16_t)0xB07Bu)

/*
 * CMP.L #imm,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): CMP's own TENTH and FINAL addressing-mode mechanism,
 * Immediate, mirroring ADD's own R0085/SUB's own R0121 establishment
 * pattern.
 *
 * Register field `100` (one more than PC-relative Indexed's own
 * `011`). `MASK = 0xF1FF` unchanged. `MATCH = 0xB0BC` (one more than
 * R0140's own `0xB0BB`, reused from ADD's own R0085 finding:
 * `AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH = 0xD0BC`).
 *
 * ONLY ONE FALLIBLE OPERATION - the single biggest structural
 * simplification of this mechanism, confirmed by direct inspection of
 * ADD's own `handle_add_l_imm_dn`: the immediate value is read
 * directly from `pc+2` and used AS the comparison operand; there is
 * no separate effective-address computation or second Memory read at
 * all, unlike every other mechanism R0124-R0141 (all of which had TWO
 * fallible operations). `.L` reads 4 bytes, `pc += 6`.
 *
 * CCR reuses CMP.L (An),Dn's own R0124 formula unchanged. No base
 * address register, no index register, nothing to alias A7 against at
 * all - the simplest mechanism in CMP's own entire surface. CMP's own
 * only direction (no Immediate destination form exists for any
 * instruction on real hardware). No new ADR.
 * See releases/R0142_CPU_Cmp_Immediate/specs/cmp_imm_dn_semantics.md.
 */
#define AM_CPU_OPCODE_CMP_L_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_L_IMM_DN_MATCH ((uint16_t)0xB0BCu)

/*
 * CMP.B #imm,Dn, CMP.W #imm,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): Immediate's own byte/word wave, CMP's own only
 * direction at this mechanism, mirroring ADD's own R0086/SUB's own
 * R0122 read-direction pattern. THIS RELEASE CLOSES CMP'S OWN ENTIRE
 * ADDRESSING-MODE SURFACE - the tenth and final mechanism's own
 * final wave.
 *
 * Same `0xF1FF` MASK shape as R0142 (register field `100` still
 * selects Immediate regardless of the opmode field); `MATCH =
 * 0xB03C` (byte, from `0xB0BC` minus the `010` opmode's own `0x80`
 * contribution) and `MATCH = 0xB07C` (word, minus `0x40`) - reused
 * from ADD's own R0086 finding (`AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH =
 * 0xD03C`, `AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH = 0xD07C`).
 *
 * Both sizes read a FULL 16-bit word regardless of width (confirmed
 * by direct inspection of ADD's own `handle_add_b_imm_dn`): the low
 * byte of a 16-bit read is used for `.B` (the high byte is padding,
 * per the 68000's own never-odd-length-instruction rule), the full
 * 16-bit read is used for `.W`. ONE fallible operation per size (the
 * immediate value itself - no effective-address computation at all,
 * reused from R0142's own finding). `pc += 4` at both sizes. No
 * base/index register, nothing to alias A7 against. Bundled into ONE
 * Release as CMP's own structural guarantee. No new ADR.
 * See releases/R0143_CPU_Cmp_Immediate_Byte_Word/specs/cmp_imm_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_CMP_B_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_B_IMM_DN_MATCH ((uint16_t)0xB03Cu)
#define AM_CPU_OPCODE_CMP_W_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMP_W_IMM_DN_MATCH ((uint16_t)0xB07Cu)

/*
 * AND.L Dn,Dn, OR.L Dn,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): first Logical-family instructions. Same
 * tightest-wildcard mask shape and forward-form register roles as
 * ADD.L/SUB.L/CMP.L (destination in bits 11-9, source in bits 2-0,
 * confirmed directly from a ground-truth decode table rather than
 * assumed) - opmode 010 (bits 8-6) selects "long size, <ea> op Dn ->
 * Dn", effective address fixed at mode 000 (Dn direct).
 *
 *   AND.L Dn,Dn: 1100 DDD 010 000 SSS   (top nibble 1100)
 *   OR.L  Dn,Dn: 1000 DDD 010 000 SSS   (top nibble 1000)
 *
 * Verified: AND.L D0,D1 = 0xC280 (0xC280 & 0xF1F8 == 0xC080).
 * OR.L D0,D1 = 0x8280 (0x8280 & 0xF1F8 == 0x8080).
 *
 * No adjacency hazard, but for a different reason than ADDA/SUBA/
 * CMPA's: opmode 011/111 in both AND's and OR's top nibbles belong to
 * MULU/MULS and DIVU/DIVS - multiply/divide share these opcode
 * spaces. There is no ANDA/ORA at all (address registers do not
 * support bitwise ops).
 *
 * CCR: X not affected, N/Z data-dependent from the result,
 * V/C unconditionally cleared - identical shape to
 * handle_clr_l/handle_not_l/handle_swap (R0006), now on a two-operand
 * instruction. No boundary-matrix testing needed (unlike ADD/SUB/CMP)
 * since V/C are fixed, not data-dependent.
 *
 * EOR was evaluated and deliberately DEFERRED, not forgotten: EOR has
 * no forward form at all (unlike AND/OR) - "EOR Dn,<ea>" is its only
 * form, living at opmode 100/101/110 with <ea> mode fixed at 000 for
 * the Dn,Dn case, and its register roles are REVERSED (bits 11-9 is
 * the SOURCE, the <ea> field is the DESTINATION that gets written) -
 * the opposite of every two-operand instruction so far. This is a
 * genuinely new mechanism, isolated to its own future Release the
 * same way ADD.L/SUB.L/CMP.L were each isolated for their own new
 * mechanism. See
 * releases/R0016_CPU_Logical_And_Or_Long/specs/logical_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_L_DN_DN_MATCH ((uint16_t)0xC080u)
#define AM_CPU_OPCODE_OR_L_DN_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_L_DN_DN_MATCH  ((uint16_t)0x8080u)

/*
 * AND.B Dn,Dn, AND.W Dn,Dn, OR.B Dn,Dn, OR.W Dn,Dn (Motorola MC68000
 * Family Programmer's Reference Manual): the "second wave" R0016
 * itself named - AND.L/OR.L's own deferred byte/word forms, bundled
 * together the same way R0016 bundled AND.L+OR.L (two mnemonics, zero
 * new mechanism between them). Same forward-form register roles as
 * the .L forms above (destination in bits 11-9, source in bits 2-0) -
 * AND/OR were never reversed-role the way EOR is. Only the opmode
 * field (bits 8-6) differs from the .L forms: 000=byte, 001=word
 * (010=long, already AND_L/OR_L above).
 *
 *   AND.B Dn,Dn: 1100 DDD 000 000 SSS
 *   AND.W Dn,Dn: 1100 DDD 001 000 SSS
 *   OR.B  Dn,Dn: 1000 DDD 000 000 SSS
 *   OR.W  Dn,Dn: 1000 DDD 001 000 SSS
 *
 * Verified by substituting opmode 000/001 for the known-correct .L
 * matches' own opmode 010: AND.L D0,D1 = 0xC280 (& 0xF1F8 == 0xC080);
 * AND.B D0,D1 = 0xC200 (& 0xF1F8 == 0xC000); AND.W D0,D1 = 0xC240
 * (& 0xF1F8 == 0xC040). OR.L D0,D1 = 0x8280 (& 0xF1F8 == 0x8080);
 * OR.B D0,D1 = 0x8200 (& 0xF1F8 == 0x8000); OR.W D0,D1 = 0x8240
 * (& 0xF1F8 == 0x8040).
 *
 * No adjacency hazard, same non-hazard shape AND.L/OR.L's own already
 * established: MULU.W lives at opmode 011 in AND's own top nibble
 * (1100), MULS.W at opmode 111 - both already excluded by
 * tests/machine/test_cpu_and.c's own OPCODE_AND_OPMODE_011_SHAPE
 * regression (0xC0C0), a different opmode value than this Release's
 * 000/001 regardless of size. DIVU.W (opmode 011) and DIVS.W (opmode
 * 111) are OR's own equivalent, already excluded by
 * OPCODE_OR_OPMODE_011_SHAPE (0x80C0). There is no ANDA/ORA at all
 * (address registers do not support bitwise ops), so no *A-family
 * exclusion is needed the way ADD/SUB/CMP each required one.
 *
 * CCR: identical fixed shape to AND.L/OR.L: X not affected, N/Z
 * data-dependent, V/C unconditionally cleared. No boundary-matrix
 * testing needed.
 *
 * Same-register case (e.g. AND.B D3,D3): a "value no-op" at the
 * narrow width (Dn & Dn == Dn, restricted to the low byte/word), NOT
 * a "flags no-op" - N/Z are still freshly computed from the unchanged
 * value, V/C freshly cleared even if they started poisoned. Same
 * framing AND.L/OR.L's own same-register tests established (R0016),
 * restated here at narrow width.
 *
 * Checked directly: no cross-mnemonic regression-opcode collision
 * exists for 0xC000/0xC040/0x8000/0x8040 in any other test file
 * (unlike R0018's EOR.B, which collided with test_cpu_cmp.c's own
 * 0xB100) - this Release is a clean, pure addition to each mnemonic's
 * own file. See
 * releases/R0019_CPU_Logical_And_Or_Byte_Word/specs/logical_and_or_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_B_DN_DN_MATCH ((uint16_t)0xC000u)
#define AM_CPU_OPCODE_AND_W_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_W_DN_DN_MATCH ((uint16_t)0xC040u)
#define AM_CPU_OPCODE_OR_B_DN_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_B_DN_DN_MATCH  ((uint16_t)0x8000u)
#define AM_CPU_OPCODE_OR_W_DN_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_W_DN_DN_MATCH  ((uint16_t)0x8040u)

/*
 * AND.L (An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): AND's own FIRST addressing-mode mechanism, Address
 * Register Indirect, mirroring ADD's own R0059/SUB's own R0087/CMP's
 * own R0124 establishment pattern for this same mechanism. This
 * Release covers AND's own forward READ-direction form specifically
 * (`Dn = Dn & <ea>`, source in `<ea>`, destination in `Dn`) - the
 * SAME direction ADD's/SUB's/CMP's own respective R0059/R0087/R0124
 * each opened with. AND's own eventual WRITE-direction mirror
 * (`<ea> = <ea> & Dn`) is a later Release in this same mechanism's own
 * two-Release read-then-write pattern (matching ADD's/SUB's own
 * establishment sequence), not this one.
 *
 * Same `0xF1F8` MASK shape as every prior `<ea>` mechanism. `MATCH =
 * 0xC090`, from AND.L Dn,Dn's own `0xC080` (R0016) via the same
 * `+0x10` mode-000-to-mode-010 step ADD's own R0059
 * (`0xD080` -> `0xD090`) used - re-derived fresh from AND's own actual
 * base value, not assumed from ADD's own numeric result.
 *
 * `handle_and_l_ai_dn` reads the 32-bit value at the address held in
 * the source address register (`read_address_register`, reused
 * unchanged), ANDs it into the destination data register, and stores
 * the result. ONE fallible Memory operation (no extension word at
 * this mechanism, confirmed by direct inspection of ADD's own
 * `handle_add_l_ai_dn`). CCR reuses AND.L Dn,Dn's own R0016 formula
 * unchanged (N/Z from result, V/C unconditionally cleared, X never
 * touched - AND is a logical, not arithmetic, instruction). A7
 * aliasing NOT APPLICABLE at Address Register Indirect (no
 * auto-modify side effect at this mechanism, reused from MOVE's own
 * R0027/ADD's own R0059/SUB's own R0087/CMP's own R0124 finding).
 * `pc += 2`. No new ADR.
 * See releases/R0144_CPU_And_Address_Register_Indirect/specs/and_ai_dn_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_L_AI_DN_MATCH ((uint16_t)0xC090u)

/*
 * AND.L Dn,(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of AND.L (An),Dn (R0144),
 * mirroring ADD's own R0060/SUB's own R0088 establishment pattern.
 *
 * `MATCH = 0xC190`, from AND.L (An),Dn's own R0144 `0xC090` via the
 * same `+0x100` read-to-write opmode step (opmode `000` -> `100`) ADD's
 * own R0059->R0060 (`0xD090` -> `0xD190`) used - re-derived fresh from
 * AND's own actual R0144 value.
 *
 * READ-MODIFY-WRITE, confirmed by direct inspection of ADD's own
 * `handle_add_l_dn_ai`: TWO fallible Memory operations - read the OLD
 * value at `<ea>` first, compute `Dn & old_value`, THEN write the
 * result back to the SAME address. If either operation fails, `Dn`
 * itself remains completely untouched (the destination write failing
 * must not have already mutated `Dn`).
 *
 * CCR reuses AND.L (An),Dn's own R0144 formula unchanged (N/Z from
 * result, V/C unconditionally cleared, X never touched). A7 aliasing
 * NOT APPLICABLE (no auto-modify at Address Register Indirect,
 * regardless of direction). `pc += 2`. No new ADR.
 * See releases/R0145_CPU_And_Address_Register_Indirect_Write/specs/and_dn_ai_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_L_DN_AI_MATCH ((uint16_t)0xC190u)

/*
 * AND.B (An),Dn, AND.W (An),Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own byte/word wave,
 * READ direction, mirroring ADD's own R0061/SUB's own R0089
 * establishment pattern.
 *
 * From AND.L (An),Dn's own R0144 `MATCH = 0xC090`, byte is opmode
 * `000` (`MATCH = 0xC010`, step `-0x80`) and word is opmode `001`
 * (`MATCH = 0xC050`, step `-0x40`) - reused from ADD's own R0061
 * finding (`AM_CPU_OPCODE_ADD_B_AI_DN_MATCH = 0xD010`,
 * `AM_CPU_OPCODE_ADD_W_AI_DN_MATCH = 0xD050`).
 *
 * `handle_and_b_ai_dn`/`handle_and_w_ai_dn` narrow R0144's own
 * address-computation shape to byte/word reads, combined with AND's
 * own forward-role, fixed-V/C-clear, X-untouched CCR shape at each
 * width. ONE fallible Memory operation per size. A7 aliasing NOT
 * APPLICABLE (no auto-modify). `pc += 2` at both sizes. Bundled into
 * ONE Release for the READ direction, matching ADD's own R0061/SUB's
 * own R0089 bundling choice (the write-direction byte/word wave is a
 * separate later Release, matching ADD's own R0062/SUB's own R0090).
 * No new ADR.
 * See releases/R0146_CPU_And_Address_Register_Indirect_Byte_Word/specs/and_ai_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_B_AI_DN_MATCH ((uint16_t)0xC010u)
#define AM_CPU_OPCODE_AND_W_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_W_AI_DN_MATCH ((uint16_t)0xC050u)

/*
 * AND.B Dn,(An), AND.W Dn,(An) (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own byte/word wave,
 * WRITE direction, mirroring ADD's own R0062/SUB's own R0090
 * establishment pattern. Completes Address Register Indirect at every
 * size and direction - the FIRST of AND's own ten mechanisms fully
 * done.
 *
 * From AND.L Dn,(An)'s own R0145 `MATCH = 0xC190`, byte is opmode
 * `100` (`MATCH = 0xC110`, step `-0x80`) and word is opmode `101`
 * (`MATCH = 0xC150`, step `-0x40`) - reused from ADD's own R0062
 * finding (`AM_CPU_OPCODE_ADD_B_DN_AI_MATCH = 0xD110`,
 * `AM_CPU_OPCODE_ADD_W_DN_AI_MATCH = 0xD150`).
 *
 * `handle_and_b_dn_ai`/`handle_and_w_dn_ai` narrow R0145's own
 * read-modify-write shape to byte/word: `am_memory_read8`/`read16`
 * then `am_memory_write8`/`write16` at the same address - the narrow
 * write functions naturally touch only their own width, so no manual
 * "preserve the untouched bytes" logic is needed (confirmed by direct
 * inspection of ADD's own `handle_add_b_dn_ai`). TWO fallible Memory
 * operations per size, same shared-bounds-check behavior as R0145's
 * own `.L`-size finding. CCR reuses R0145's own formula unchanged. A7
 * aliasing NOT APPLICABLE. `pc += 2` at both sizes. No new ADR.
 * See releases/R0147_CPU_And_Address_Register_Indirect_Write_Byte_Word/specs/and_dn_ai_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_B_DN_AI_MATCH ((uint16_t)0xC110u)
#define AM_CPU_OPCODE_AND_W_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_W_DN_AI_MATCH ((uint16_t)0xC150u)

/*
 * AND.L (An)+,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): AND's own SECOND addressing-mode mechanism, Postincrement,
 * READ direction, mirroring ADD's own R0063/SUB's own R0091
 * establishment pattern.
 *
 * From AND.L (An),Dn's own R0144 `MATCH = 0xC090`, Postincrement is
 * ea-mode `011` (`+0x08` step from Address Register Indirect's own
 * `010`). `MATCH = 0xC098`, reused from ADD's own R0063 finding
 * (`AM_CPU_OPCODE_ADD_L_PI_DN_MATCH = 0xD098`, from its own `0xD090`).
 *
 * READ-THEN-INCREMENT ordering, confirmed by direct inspection of
 * ADD's own `handle_add_l_pi_dn`: the source is read at the
 * PRE-increment address FIRST; only on a successful read is the
 * address register incremented by 4 (the `.L` operand's own width).
 * A failed read leaves the address register completely untouched. ONE
 * fallible Memory operation. A7 exception NOT APPLICABLE at `.L` size
 * (the `+2`/`-2` A7 stack-alignment exception only matters for
 * byte-size Postincrement/Predecrement). CCR reuses AND.L (An),Dn's
 * own R0144 formula unchanged. `pc += 2`. No new ADR.
 * See releases/R0148_CPU_And_Postincrement/specs/and_pi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_L_PI_DN_MATCH ((uint16_t)0xC098u)

/*
 * AND.L Dn,(An)+ (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of AND.L (An)+,Dn (R0148),
 * mirroring ADD's own R0064/SUB's own R0092 establishment pattern.
 *
 * `MATCH = 0xC198`, from AND.L Dn,(An)'s own R0145 `0xC190` via the
 * same ea-mode `011` `+0x08` step ADD's own R0060->R0064
 * (`0xD190` -> `0xD198`) used - re-derived fresh from AND's own actual
 * R0145 value.
 *
 * READ-MODIFY-WRITE THEN INCREMENT, confirmed by direct inspection of
 * ADD's own `handle_add_l_dn_pi`: read the old value at the
 * PRE-increment address, compute the AND result, write it back to
 * that SAME pre-increment address, THEN increment the address
 * register by 4 - only after a successful write. If the read or the
 * write fails, the address register remains completely untouched.
 *
 * CCR reuses AND.L Dn,(An)'s own R0145 formula unchanged. A7 exception
 * NOT APPLICABLE at `.L` size, same as R0148's own finding. `pc += 2`.
 * No new ADR.
 * See releases/R0149_CPU_And_Postincrement_Write/specs/and_dn_pi_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_L_DN_PI_MATCH ((uint16_t)0xC198u)

/*
 * AND.B (An)+,Dn / AND.W (An)+,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Postincrement's own byte/word wave,
 * READ direction, mirroring ADD's own R0065/SUB's own R0091-R0092
 * establishment pattern at this mechanism.
 *
 * From R0148's own `.L` `MATCH = 0xC098`, byte is opmode `000`
 * (`MATCH = 0xC018`) and word is opmode `001` (`MATCH = 0xC058`) -
 * the established mode-2-6 opmode step, cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_B_PI_DN_MATCH = 0xD018` /
 * `AM_CPU_OPCODE_ADD_W_PI_DN_MATCH = 0xD058`.
 *
 * Combines R0146's own narrow-read, two-sided partial-width AND idiom
 * (destination upper bits preserved) with R0148's own read-then-
 * increment Postincrement ordering, including the byte-size A7
 * stack-alignment exception (`postincrement_byte_amount`, advance by
 * 2 not 1 for A7, re-confirmed independently at this mechanism for
 * AND). ONE fallible Memory operation per size. CCR reuses R0146's
 * own byte/word formula unchanged. `pc += 2` at both sizes. No new
 * ADR.
 * See releases/R0150_CPU_And_Postincrement_Byte_Word/specs/and_pi_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_B_PI_DN_MATCH ((uint16_t)0xC018u)
#define AM_CPU_OPCODE_AND_W_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_W_PI_DN_MATCH ((uint16_t)0xC058u)

/*
 * AND.B Dn,(An)+ / AND.W Dn,(An)+ (Motorola MC68000 Family
 * Programmer's Reference Manual): Postincrement's own byte/word wave,
 * WRITE direction, the mirror of R0150, mirroring ADD's own R0065
 * write-direction counterpart at this mechanism.
 *
 * From R0149's own `.L` `MATCH = 0xC198`, byte is opmode `100`
 * (`MATCH = 0xC118`) and word is opmode `101` (`MATCH = 0xC158`) -
 * the established mode-2-6 opmode step, cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_B_DN_PI_MATCH = 0xD118` /
 * `AM_CPU_OPCODE_ADD_W_DN_PI_MATCH = 0xD158`.
 *
 * READ-MODIFY-WRITE THEN INCREMENT, confirmed by direct inspection of
 * ADD's own `handle_add_b_dn_pi`/`handle_add_w_dn_pi`: read the old
 * value at the PRE-increment address, compute the AND result, write
 * it back to that SAME pre-increment address, THEN increment the
 * address register - only after a successful write. The byte-size A7
 * stack-alignment exception (`postincrement_byte_amount`) applies
 * identically to the WRITE direction, re-confirmed independently (not
 * merely assumed to transfer from R0150's own READ-direction finding).
 * Word size has no such exception at either direction. TWO fallible
 * Memory operations per size, sharing one bounds check at the same
 * address (the "shared bounds check" finding first established at
 * R0145, re-confirmed at R0147/R0149).
 *
 * CCR reuses R0147's own byte/word write-direction formula unchanged.
 * `pc += 2` at both sizes. No new ADR.
 * See releases/R0151_CPU_And_Postincrement_Write_Byte_Word/specs/and_dn_pi_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_B_DN_PI_MATCH ((uint16_t)0xC118u)
#define AM_CPU_OPCODE_AND_W_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_W_DN_PI_MATCH ((uint16_t)0xC158u)

/*
 * AND.L -(An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): AND's own THIRD addressing-mode mechanism, Predecrement,
 * mirroring ADD's own R0066/SUB's own R0095/CMP's own R0128
 * establishment pattern.
 *
 * `MATCH = 0xC0A0`, from AND.L (An),Dn's own R0144 `0xC090` via the
 * ea-mode `010` -> `100` step, cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_L_PD_DN_MATCH = 0xD0A0` (from `0xD090`).
 *
 * DECREMENT-THEN-READ ordering, confirmed by direct inspection of
 * ADD's own `handle_add_l_pd_dn`: the decrement is computed FIRST into
 * a local, the read happens at the NEW (post-decrement) address, and
 * the address-register write is committed ONLY on a successful read -
 * the OPPOSITE ordering from Postincrement's own read-then-modify,
 * independently re-confirmed for AND (not assumed symmetric merely
 * because CMP's own R0128 already established it for CMP). ONE
 * fallible Memory operation. A7 aliasing applicable, decrement reaches
 * usp/ssp itself.
 *
 * CCR reuses AND.L (An),Dn's own R0144 formula unchanged. `pc += 2`.
 * No new ADR.
 * See releases/R0152_CPU_And_Predecrement/specs/and_pd_dn_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_L_PD_DN_MATCH ((uint16_t)0xC0A0u)

/*
 * AND.L Dn,-(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of AND.L -(An),Dn (R0152),
 * mirroring ADD's own R0067/SUB's own R0096 establishment pattern.
 *
 * `MATCH = 0xC1A0`, from R0152's own `0xC0A0` via the established
 * `+0x100` write-opmode step, cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_L_DN_PD_MATCH = 0xD1A0` (from `0xD0A0`).
 *
 * DECREMENT-THEN-READ-MODIFY-WRITE, confirmed by direct inspection of
 * ADD's own `handle_add_l_dn_pd`: the decrement is computed FIRST into
 * a local, the read AND the write both happen at that SAME new
 * (post-decrement) address, and the address-register write is
 * committed ONLY after a successful WRITE (not merely after the read,
 * unlike the read-only direction) - if either the read or the write
 * fails, the address register remains completely untouched.
 *
 * TWO fallible Memory operations, sharing one bounds check at the same
 * address (the "shared bounds check" finding first established at
 * R0145, re-confirmed at R0147/R0149/R0151). CCR reuses AND.L
 * Dn,(An)'s own R0145 write-direction formula unchanged. A7 aliasing
 * applicable, decrement reaches usp/ssp itself. `pc += 2`. No new ADR.
 * See releases/R0153_CPU_And_Predecrement_Write/specs/and_dn_pd_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_L_DN_PD_MATCH ((uint16_t)0xC1A0u)

/*
 * AND.B -(An),Dn / AND.W -(An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Predecrement's own byte/word wave,
 * READ direction, mirroring ADD's own R0068/SUB's own R0097-R0098
 * pattern at this mechanism.
 *
 * From R0152's own `.L` `MATCH = 0xC0A0`, byte is opmode `000`
 * (`MATCH = 0xC020`) and word is opmode `001` (`MATCH = 0xC060`) -
 * the established mode-2-6 opmode step, cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_B_PD_DN_MATCH = 0xD020` /
 * `AM_CPU_OPCODE_ADD_W_PD_DN_MATCH = 0xD060`.
 *
 * Combines R0146's own narrow-read, two-sided partial-width AND idiom
 * (destination upper bits preserved) with R0152's own decrement-then-
 * read Predecrement ordering, including the byte-size A7 stack-
 * alignment exception (`predecrement_byte_amount`, decrement by 2 not
 * 1 for A7) - the FIRST Release to actually exercise this exception
 * for AND (R0152 opened at `.L` size only, where it does not apply).
 * ONE fallible Memory operation per size. CCR reuses R0146's own
 * byte/word formula unchanged. `pc += 2` at both sizes.
 *
 * **RELEASE GRANULARITY**: READ direction only - following AND's own
 * established split-by-direction convention (R0146/R0147, R0150/R0151),
 * NOT ADD's own R0068 single-Release bundling of both directions at
 * this mechanism. No new ADR.
 * See releases/R0154_CPU_And_Predecrement_Byte_Word/specs/and_pd_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_B_PD_DN_MATCH ((uint16_t)0xC020u)
#define AM_CPU_OPCODE_AND_W_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_W_PD_DN_MATCH ((uint16_t)0xC060u)

/*
 * AND.B Dn,-(An) / AND.W Dn,-(An) (Motorola MC68000 Family
 * Programmer's Reference Manual): Predecrement's own byte/word wave,
 * WRITE direction, completing the mechanism ADD's own R0068 bundled
 * into one Release but which AND's own fresh sub-streak has
 * consistently split by direction at every prior mechanism.
 *
 * From R0154's own byte/word read-direction `MATCH = 0xC020`/`0xC060`,
 * the write direction is at the established `+0x100` opmode step
 * (`MATCH = 0xC120`/`0xC160`), cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_B_DN_PD_MATCH = 0xD120` /
 * `AM_CPU_OPCODE_ADD_W_DN_PD_MATCH = 0xD160`.
 *
 * DECREMENT-THEN-READ-MODIFY-WRITE at narrow width, confirmed by
 * direct inspection of ADD's own `handle_add_b_dn_pd`/
 * `handle_add_w_dn_pd`: combines R0153's own `.L`-size decrement-
 * then-read-modify-write ordering with R0147's own narrow-width
 * write-direction idiom. The byte-size A7 stack-alignment exception
 * (`predecrement_byte_amount`) applies identically to the WRITE
 * direction, re-confirmed independently (not merely assumed to
 * transfer from R0154's own READ-direction finding). Word size has no
 * such exception at either direction. TWO fallible Memory operations
 * per size, sharing one bounds check at the same address (the
 * "shared bounds check" finding, re-confirmed).
 *
 * CCR reuses R0147's own byte/word write-direction formula unchanged.
 * `pc += 2` at both sizes. No new ADR.
 * See releases/R0155_CPU_And_Predecrement_Write_Byte_Word/specs/and_dn_pd_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_B_DN_PD_MATCH ((uint16_t)0xC120u)
#define AM_CPU_OPCODE_AND_W_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_W_DN_PD_MATCH ((uint16_t)0xC160u)

/*
 * AND.L (d16,An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): AND's own FOURTH addressing-mode mechanism, Displacement,
 * mirroring ADD's own R0069/SUB's own R0099/CMP's own R0130
 * establishment pattern.
 *
 * `MATCH = 0xC0A8`, from AND.L (An),Dn's own R0144 `0xC090` via the
 * ea-mode `010` -> `101` step (`+0x18`), cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_L_DI_DN_MATCH = 0xD0A8` (from
 * `0xD090`).
 *
 * *** AND's own FIRST mechanism with an extension word. *** Confirmed
 * by direct inspection of ADD's own `handle_add_l_di_dn`: the 16-bit
 * displacement extension word is read FIRST, at `pc+2`, sign-extended
 * to 32 bits; the effective address is `An + displacement`; only THEN
 * is the destination read. TWO fallible Memory operations (extension
 * word, then effective address) - on EITHER failure, `pc` is NOT
 * advanced. No A7 exception (no auto-modify side effect, same as
 * every prior mnemonic's own finding at this mechanism).
 *
 * CCR reuses AND.L (An),Dn's own R0144 formula unchanged. `pc += 4`
 * for the FIRST time (opcode word + one 16-bit extension word). No new
 * ADR.
 * See releases/R0156_CPU_And_Displacement/specs/and_di_dn_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_L_DI_DN_MATCH ((uint16_t)0xC0A8u)

/*
 * AND.L Dn,(d16,An) (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of AND.L (d16,An),Dn (R0156),
 * mirroring ADD's own R0070/SUB's own R0100 establishment pattern.
 *
 * `MATCH = 0xC1A8`, from R0156's own `0xC0A8` via the established
 * `+0x100` write-opmode step, cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_L_DN_DI_MATCH = 0xD1A8` (from `0xD0A8`).
 *
 * EXTENSION-WORD-FIRST READ-MODIFY-WRITE, confirmed by direct
 * inspection of ADD's own `handle_add_l_dn_di`: the extension word is
 * read FIRST (fallible operation #1), the effective address is
 * computed, THEN the destination is read (fallible operation #2) and
 * written (fallible operation #3) at that same address. *** THREE
 * FALLIBLE MEMORY OPERATIONS - A GENUINELY NEW COUNT FOR AND ***,
 * different from every prior mechanism's own two-operation write
 * shape (Address Register Indirect/Postincrement/Predecrement write
 * directions all had exactly two). On ANY failure, `cpu` is completely
 * unmodified and `pc` is NOT advanced.
 *
 * CCR reuses AND.L Dn,(An)'s own R0145 write-direction formula
 * unchanged. No A7 exception. `pc += 4`. No new ADR.
 * See releases/R0157_CPU_And_Displacement_Write/specs/and_dn_di_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_L_DN_DI_MATCH ((uint16_t)0xC1A8u)

/*
 * AND.B (d16,An),Dn / AND.W (d16,An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Displacement's own byte/word wave,
 * READ direction, mirroring ADD's own R0071/SUB's own R0101-R0102
 * pattern at this mechanism.
 *
 * From R0156's own `.L` `MATCH = 0xC0A8`, byte is opmode `000`
 * (`MATCH = 0xC028`) and word is opmode `001` (`MATCH = 0xC068`) -
 * the established mode-2-6 opmode step, cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_B_DI_DN_MATCH = 0xD028` /
 * `AM_CPU_OPCODE_ADD_W_DI_DN_MATCH = 0xD068`.
 *
 * Combines R0146's own narrow-read, two-sided partial-width AND idiom
 * with R0156's own extension-word-first Displacement address-
 * computation shape. TWO fallible Memory operations per size
 * (extension word, effective address). NO A7 exception at either
 * size - Displacement has no auto-modify side effect at all, so
 * neither byte-size stack-alignment exception (postincrement's or
 * predecrement's) applies here, re-confirmed explicitly for AND per
 * ADD's own R0071 finding. CCR reuses R0146's own byte/word formula
 * unchanged. `pc += 4` at both sizes.
 *
 * **RELEASE GRANULARITY**: READ direction only - following AND's own
 * established split-by-direction convention (R0146/R0147, R0150/R0151,
 * R0154/R0155), NOT ADD's own R0071 single-Release bundling of all
 * four byte/word forms. No new ADR.
 * See releases/R0158_CPU_And_Displacement_Byte_Word/specs/and_di_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_B_DI_DN_MATCH ((uint16_t)0xC028u)
#define AM_CPU_OPCODE_AND_W_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_W_DI_DN_MATCH ((uint16_t)0xC068u)

/*
 * AND.B Dn,(d16,An) / AND.W Dn,(d16,An) (Motorola MC68000 Family
 * Programmer's Reference Manual): Displacement's own byte/word wave,
 * WRITE direction, completing the mechanism ADD's own R0071 bundled
 * into one Release but which AND's own fresh sub-streak has
 * consistently split by direction at every prior mechanism.
 *
 * From R0158's own byte/word read-direction `MATCH = 0xC028`/`0xC068`,
 * the write direction is at the established `+0x100` opmode step
 * (`MATCH = 0xC128`/`0xC168`), cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_B_DN_DI_MATCH = 0xD128` /
 * `AM_CPU_OPCODE_ADD_W_DN_DI_MATCH = 0xD168`.
 *
 * EXTENSION-WORD-FIRST READ-MODIFY-WRITE at narrow width, confirmed by
 * direct inspection of ADD's own `handle_add_b_dn_di`/
 * `handle_add_w_dn_di`: combines R0157's own `.L`-size three-fallible-
 * operation shape (extension word, destination read, destination
 * write) with R0147's own narrow-width write-direction idiom. NO A7
 * exception at either size, re-confirmed independently for the WRITE
 * direction (not merely assumed to transfer from R0158's own READ-
 * direction finding).
 *
 * CCR reuses R0147's own byte/word write-direction formula unchanged.
 * `pc += 4` at both sizes. No new ADR.
 * See releases/R0159_CPU_And_Displacement_Write_Byte_Word/specs/and_dn_di_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_B_DN_DI_MATCH ((uint16_t)0xC128u)
#define AM_CPU_OPCODE_AND_W_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_W_DN_DI_MATCH ((uint16_t)0xC168u)

/*
 * AND.L (d8,An,Xn),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): AND's own FIFTH addressing-mode mechanism, Indexed,
 * mirroring ADD's own R0072/SUB's own R0105/CMP's own R0132
 * establishment pattern.
 *
 * `MATCH = 0xC0B0`, from AND.L (An),Dn's own R0144 `0xC090` via the
 * ea-mode `010` -> `110` step (`+0x20`), cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_L_IX_DN_MATCH = 0xD0B0` (from
 * `0xD090`).
 *
 * Reuses MOVE's own R0041/ADD's own R0072/SUB's own R0105/CMP's own
 * R0132 brief-extension-word index-decode formula, confirmed by direct
 * inspection of ADD's own `handle_add_l_ix_dn`: bit 15 = index type
 * (0=Dn, 1=An), bits 14-12 = index register, bit 11 = index size
 * (0=word sign-extended, 1=long), bits 7-0 = 8-bit signed
 * displacement; effective address = base + index(sign-extended per
 * its own size bit) + displacement. `read_address_register` reused
 * for both the base AND the index role. TWO fallible Memory operations
 * (extension word, effective address). A7 aliasing NOT APPLICABLE to
 * the base (no auto-modify); APPLICABLE to the index role.
 *
 * CCR reuses AND.L (An),Dn's own R0144 formula unchanged. `pc += 4`.
 * No new ADR.
 * See releases/R0160_CPU_And_Indexed/specs/and_ix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_L_IX_DN_MATCH ((uint16_t)0xC0B0u)

/*
 * AND.L Dn,(d8,An,Xn) (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of AND.L (d8,An,Xn),Dn (R0160),
 * mirroring ADD's own R0073/SUB's own R0106 establishment pattern.
 *
 * `MATCH = 0xC1B0`, from R0160's own `0xC0B0` via the established
 * `+0x100` write-opmode step, cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_L_DN_IX_MATCH = 0xD1B0` (from `0xD0B0`).
 *
 * Combines R0157's own `.L`-size three-fallible-operation extension-
 * word-first read-modify-write shape with R0160's own brief-
 * extension-word index-decode formula, confirmed by direct inspection
 * of ADD's own `handle_add_l_dn_ix`. THREE fallible Memory operations
 * (extension word, destination read, destination write), the read and
 * write sharing one bounds check at the same address (the "shared
 * bounds check" finding, re-confirmed). A7 aliasing NOT APPLICABLE to
 * the base role; APPLICABLE to the index role, re-confirmed
 * independently for the WRITE direction too.
 *
 * CCR reuses AND.L Dn,(An)'s own R0145 write-direction formula
 * unchanged. `pc += 4`. No new ADR.
 * See releases/R0161_CPU_And_Indexed_Write/specs/and_dn_ix_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_L_DN_IX_MATCH ((uint16_t)0xC1B0u)

/*
 * AND.B (d8,An,Xn),Dn / AND.W (d8,An,Xn),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Indexed's own byte/word wave, READ
 * direction, mirroring ADD's own R0074/SUB's own R0107-R0108 pattern
 * at this mechanism.
 *
 * From R0160's own `.L` `MATCH = 0xC0B0`, byte is opmode `000`
 * (`MATCH = 0xC030`) and word is opmode `001` (`MATCH = 0xC070`) -
 * the established mode-2-6 opmode step, cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_B_IX_DN_MATCH = 0xD030` /
 * `AM_CPU_OPCODE_ADD_W_IX_DN_MATCH = 0xD070`.
 *
 * Combines R0146's own narrow-read, two-sided partial-width AND idiom
 * with R0160's own brief-extension-word index-decode address-
 * computation shape. TWO fallible Memory operations per size
 * (extension word, effective address). NO A7 exception at either
 * size, for either the base or the index role - Indexed has no
 * auto-modify side effect at all, re-confirmed explicitly for AND per
 * ADD's own R0074 finding. CCR reuses R0146's own byte/word formula
 * unchanged. `pc += 4` at both sizes.
 *
 * **RELEASE GRANULARITY**: READ direction only - following AND's own
 * established split-by-direction convention (R0146/R0147, R0150/R0151,
 * R0154/R0155, R0158/R0159), NOT ADD's own R0074 single-Release
 * bundling of all four byte/word forms. No new ADR.
 * See releases/R0162_CPU_And_Indexed_Byte_Word/specs/and_ix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_B_IX_DN_MATCH ((uint16_t)0xC030u)
#define AM_CPU_OPCODE_AND_W_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_W_IX_DN_MATCH ((uint16_t)0xC070u)

/*
 * AND.B Dn,(d8,An,Xn) / AND.W Dn,(d8,An,Xn) (Motorola MC68000 Family
 * Programmer's Reference Manual): Indexed's own byte/word wave, WRITE
 * direction, mirroring ADD's own R0074/SUB's own R0107-R0108 pattern
 * at this mechanism.
 *
 * From R0162's own byte/word READ-direction `MATCH = 0xC030`/`0xC070`,
 * write is opmode `100`/`101` (`MATCH = 0xC130`/`0xC170`) via the
 * established `+0x100` write-opmode step, cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_B_DN_IX_MATCH = 0xD130` /
 * `AM_CPU_OPCODE_ADD_W_DN_IX_MATCH = 0xD170`.
 *
 * Combines R0159's own byte/word write-direction narrow read-modify-
 * write idiom with R0160's own brief-extension-word index-decode
 * address-computation shape. THREE fallible Memory operations per
 * size (extension word, destination read, destination write), the
 * read and write sharing one bounds check at the same address (the
 * "shared bounds check" finding, re-confirmed). NO A7 exception at
 * either size, for either the base or the index role - Indexed has no
 * auto-modify side effect at all, re-confirmed explicitly for the
 * WRITE direction too, per ADD's own R0074 finding. CCR reuses R0147's
 * own byte/word write-direction formula unchanged. `pc += 4` at both
 * sizes.
 *
 * **RELEASE GRANULARITY**: WRITE direction, completing Indexed's own
 * byte/word wave at every size and direction - the FIFTH of AND's own
 * ten mechanisms to reach that full state - following AND's own
 * established split-by-direction convention. No new ADR.
 * See releases/R0163_CPU_And_Indexed_Byte_Word_Write/specs/and_dn_ix_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_B_DN_IX_MATCH ((uint16_t)0xC130u)
#define AM_CPU_OPCODE_AND_W_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_AND_W_DN_IX_MATCH ((uint16_t)0xC170u)

/*
 * AND.L (xxx).W,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the SIXTH AND addressing-mode mechanism - Absolute Short,
 * mirroring MOVE's own R0045/ADD's own R0075 establishment pattern.
 * Deliberately scoped to `.L` only, read direction only, mirroring
 * R0144's/R0148's/R0152's/R0156's/R0160's own "long first, new
 * mechanism in isolation" pattern. THE FIRST AND MECHANISM LIVING IN
 * MC68000 ADDRESSING MODE 111 (the "extended" mode).
 *
 * *** A NEW MASK SHAPE: unlike every prior AND addressing-mode row
 * (ea-mode 010 through 110), whose own low 3 bits (the An/Xn register
 * field) were always WILDCARDED, this mode's own low 3 bits are a
 * SUB-MODE SELECTOR (000 = absolute short, 001 = absolute long,
 * 010/011 = PC-relative forms, 100 = immediate) - a FIXED part of the
 * pattern, not a variable register - re-verified fresh via direct
 * inspection of ADD's own R0075 finding rather than assumed to
 * transfer merely because both are ADD/AND. `AM_CPU_OPCODE_AND_L_AW_DN_MASK
 * = 0xF1FF` (not `0xF1F8` - the low 3 bits are now FIXED). From
 * R0144's own baseline `MATCH = 0xC090` (ea-mode 010), Absolute Short
 * is ea-mode 111, sub-mode 000: `AM_CPU_OPCODE_AND_L_AW_DN_MATCH =
 * 0xC0B8` (opmode 010 unchanged, `+0x28` from the ea-mode step),
 * cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_L_AW_DN_MATCH = 0xD0B8`.
 *
 * Effective address = sign-extend(16-bit extension word) to 32 bits -
 * reused unchanged from MOVE's own R0045/ADD's own R0075 finding. No
 * `read_address_register` call at all - the first AND addressing-mode
 * handler with zero register reads for its own address computation.
 *
 * A7 ALIASING: NOT APPLICABLE. This is the first AND addressing mode
 * where this is true by construction (no register operand at all), a
 * THIRD distinct reason (after "no auto-modify" for Displacement/
 * Indexed) for A7-independence, reused from ADD's own R0075 finding.
 *
 * Two sequential fallible Memory reads (extension word, then
 * effective address), reapplying R0156's own two-step-fallible-read
 * discipline unchanged.
 *
 * CCR: IDENTICAL formula to R0144's own finding (N/Z data-dependent,
 * V/C unconditionally cleared, X never touched).
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit extension word).
 *
 * No adjacency hazard: re-confirmed against AND's own Address Register
 * Indirect/Postincrement/Predecrement/Displacement/Indexed/Dn,Dn rows
 * (different ea-mode or opmode) and MULU.W's own opmode-011 shape -
 * AND's own FIRST SIX-sibling non-collision proof.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 21st
 * consecutive Release in AND's own fresh sub-streak (41st overall
 * since R0123's own ADR-0008). ADR-0005 (CPU-Memory interaction) is
 * unaffected - the same `am_memory_read16`/`read32` primitives.
 * ADR-0007 (opcode dispatch table) is unaffected - one more row with
 * its own MASK/MATCH pair. See
 * releases/R0164_CPU_And_Absolute_Short/specs/and_aw_dn_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_L_AW_DN_MATCH ((uint16_t)0xC0B8u)

/*
 * AND.L Dn,(xxx).W (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of AND.L (xxx).W,Dn (R0164),
 * mirroring ADD's own R0076 establishment pattern.
 *
 * `AM_CPU_OPCODE_AND_L_DN_AW_MASK = 0xF1FF` (identical to R0164's own
 * mask - unchanged). `AM_CPU_OPCODE_AND_L_DN_AW_MATCH = 0xC1B8` (from
 * R0164's own `MATCH = 0xC0B8` via the established `+0x100`
 * write-opmode step), cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_L_DN_AW_MATCH = 0xD1B8`.
 *
 * Combines R0157's own extension-word-first read-modify-write
 * ordering with R0164's own no-base-register address computation
 * (effective address = sign-extend(16-bit extension word) to 32
 * bits). THREE fallible Memory operations (extension word,
 * destination read, destination write), the read and write sharing
 * one bounds check at the same address (the "shared bounds check"
 * finding, re-confirmed).
 *
 * A7 ALIASING: NOT APPLICABLE, re-confirmed for the WRITE direction
 * too - Absolute Short has no register operand at all, the same
 * construction reason established at R0164.
 *
 * CCR reuses R0145's own write-direction formula unchanged. `pc += 4`.
 * No new ADR.
 * See releases/R0165_CPU_And_Absolute_Short_Write/specs/and_dn_aw_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_L_DN_AW_MATCH ((uint16_t)0xC1B8u)

/*
 * AND.B (xxx).W,Dn / AND.W (xxx).W,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Short's own byte/word wave,
 * READ direction, mirroring ADD's own R0077 establishment pattern at
 * this mechanism.
 *
 * From R0164's own `.L` `MATCH = 0xC0B8`, byte is opmode `000`
 * (`MATCH = 0xC038`) and word is opmode `001` (`MATCH = 0xC078`) -
 * the established opmode step, cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_B_AW_DN_MATCH = 0xD038` /
 * `AM_CPU_OPCODE_ADD_W_AW_DN_MATCH = 0xD078`. `MASK = 0xF1FF`
 * (identical to R0164's own mask - the low 3 bits remain the fixed
 * sub-mode selector at every opmode, unchanged).
 *
 * Combines R0146's own narrow-read, two-sided partial-width AND idiom
 * with R0164's own no-base-register address computation. TWO fallible
 * Memory operations per size (extension word, effective address). A7
 * ALIASING NOT APPLICABLE at either size - Absolute Short has no
 * register operand at all, the same construction reason established
 * at R0164; genuinely simpler than Indexed's/Displacement's own
 * byte-size auto-modify exceptions, since there is no auto-modify
 * possible here at any size. CCR reuses R0146's own byte/word formula
 * unchanged. `pc += 4` at both sizes.
 *
 * **RELEASE GRANULARITY**: READ direction, both sizes bundled into
 * one Release - unlike AND's own established split-by-DIRECTION
 * convention at auto-modify mechanisms, Absolute Short's own byte/word
 * split is by SIZE only within the read direction, since there is no
 * further sub-case (no A7 exception, no auto-modify) to warrant
 * splitting further. No new ADR.
 * See releases/R0166_CPU_And_Absolute_Short_Byte_Word/specs/and_aw_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_B_AW_DN_MATCH ((uint16_t)0xC038u)
#define AM_CPU_OPCODE_AND_W_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_W_AW_DN_MATCH ((uint16_t)0xC078u)

/*
 * AND.B Dn,(xxx).W / AND.W Dn,(xxx).W (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Short's own byte/word wave,
 * WRITE direction, mirroring ADD's own R0078 establishment pattern at
 * this mechanism.
 *
 * From R0166's own byte/word READ-direction `MATCH = 0xC038`/`0xC078`,
 * write is opmode `100`/`101` (`MATCH = 0xC138`/`0xC178`) via the
 * established `+0x100` write-opmode step, cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_B_DN_AW_MATCH = 0xD138` /
 * `AM_CPU_OPCODE_ADD_W_DN_AW_MATCH = 0xD178`. `MASK = 0xF1FF` for both
 * (identical to R0164's own mask, unchanged).
 *
 * Combines R0165's own extension-word-first read-modify-write ordering
 * with R0164's own no-base-register address computation, narrowed to
 * byte/word width. THREE fallible Memory operations per size
 * (extension word, destination read, destination write), the read and
 * write sharing one bounds check at the same address (the "shared
 * bounds check" finding, re-confirmed). A7 ALIASING NOT APPLICABLE at
 * either size, re-confirmed for the WRITE direction too - Absolute
 * Short has no register operand at all. CCR reuses R0147's own
 * byte/word write-direction formula unchanged. `pc += 4` at both
 * sizes.
 *
 * **RELEASE GRANULARITY**: WRITE direction, completing Absolute
 * Short's own byte/word wave at every size and direction - the SIXTH
 * of AND's own ten mechanisms to reach that full state. No new ADR.
 * See releases/R0167_CPU_And_Absolute_Short_Byte_Word_Write/specs/and_dn_aw_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_B_DN_AW_MATCH ((uint16_t)0xC138u)
#define AM_CPU_OPCODE_AND_W_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_W_DN_AW_MATCH ((uint16_t)0xC178u)

/*
 * AND.L (xxx).L,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the SEVENTH AND addressing-mode mechanism - Absolute Long,
 * MC68000 mode 111 with register-field sub-selector `001` (fixed,
 * distinct from Absolute Short's own `000`). Establishes the
 * mechanism first at `.L` size, read direction, mirroring MOVE's own
 * R0049/ADD's own R0078 establishment pattern.
 *
 * Same MASK shape as R0164 (`0xF1FF`) - only the MATCH's own low 3
 * bits change from `000` to `001`. `AM_CPU_OPCODE_AND_L_AL_DN_MATCH =
 * 0xC0B9` (from R0164's own `0xC0B8`, flipping bit 0 to select
 * sub-mode `001` instead of `000`), cross-checked against ADD's own
 * actual `AM_CPU_OPCODE_ADD_L_AL_DN_MATCH = 0xD0B9` and MOVE's own
 * actual `AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH = 0x2039`.
 *
 * *** RE-VERIFIED, NOT ASSUMED: only TWO fallible Memory operations,
 * not three ***. A GENUINE FACT reused directly from ADD's own R0078
 * finding: the 32-bit absolute address is read with a SINGLE
 * `am_memory_read32` call at `pc+2`, NOT two separate 16-bit reads
 * combined by hand - already big-endian, most-significant-byte-first,
 * matching the real MC68000's own instruction-stream convention for a
 * 32-bit value spanning two consecutive extension words. No sign-
 * extension either - the 32-bit value read directly IS the address,
 * since it is already full-width (unlike Absolute Short's own 16-bit
 * value). This means Absolute Long's own handler has only TWO
 * fallible Memory operations (the address-word read, then the
 * effective-address read) for the READ direction, the SAME count as
 * R0156's own Displacement mechanism.
 *
 * PC advancement: pc += 6 (opcode word + FOUR bytes forming the
 * 32-bit absolute address) - a NEW advancement amount for AND, never
 * used before in AND's own history (every prior AND addressing mode
 * used only pc += 2 or pc += 4), but already established by MOVE's
 * own R0049/ADD's own R0078.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as
 * Absolute Short (R0164-R0167) - no register operand at all.
 *
 * CCR: IDENTICAL formula to R0144's own finding. No new ADR.
 * See releases/R0168_CPU_And_Absolute_Long/specs/and_al_dn_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_L_AL_DN_MATCH ((uint16_t)0xC0B9u)

/*
 * AND.L Dn,(xxx).L (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of AND.L (xxx).L,Dn (R0168),
 * mirroring ADD's own R0079 establishment pattern.
 *
 * `AM_CPU_OPCODE_AND_L_DN_AL_MASK = 0xF1FF` (identical to R0168's own
 * mask - unchanged). `AM_CPU_OPCODE_AND_L_DN_AL_MATCH = 0xC1B9` (from
 * R0168's own `MATCH = 0xC0B9` via the established `+0x100`
 * write-opmode step), cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_L_DN_AL_MATCH = 0xD1B9`.
 *
 * Combines R0165's own extension-word-first read-modify-write
 * ordering with R0168's own single-32-bit-read, no-sign-extension
 * address computation. THREE fallible Memory operations (address-word
 * read, destination read, destination write), the read and write
 * sharing one bounds check at the same address (the "shared bounds
 * check" finding, re-confirmed) - re-verified fresh via direct
 * inspection of ADD's own `handle_add_l_dn_al`, not assumed from the
 * READ direction's own TWO-operation count.
 *
 * A7 ALIASING: NOT APPLICABLE, re-confirmed for the WRITE direction
 * too - Absolute Long has no register operand at all, the same
 * construction reason established at R0164/R0168.
 *
 * CCR reuses R0145's own write-direction formula unchanged. `pc += 6`.
 * No new ADR.
 * See releases/R0169_CPU_And_Absolute_Long_Write/specs/and_dn_al_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_L_DN_AL_MATCH ((uint16_t)0xC1B9u)

/*
 * AND.B (xxx).L,Dn / AND.W (xxx).L,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Long's own byte/word wave,
 * READ direction, mirroring ADD's own R0079-R0080 establishment
 * pattern at this mechanism.
 *
 * From R0168's own `.L` `MATCH = 0xC0B9`, byte is opmode `000`
 * (`MATCH = 0xC039`) and word is opmode `001` (`MATCH = 0xC079`) -
 * the established opmode step, cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_B_AL_DN_MATCH = 0xD039` /
 * `AM_CPU_OPCODE_ADD_W_AL_DN_MATCH = 0xD079`. `MASK = 0xF1FF` for both
 * (identical to R0168's own mask, unchanged).
 *
 * Combines R0146's own narrow-read, two-sided partial-width AND idiom
 * with R0168's own single-32-bit-read, no-sign-extension address
 * computation. TWO fallible Memory operations per size (address-word
 * read, effective address). A7 ALIASING NOT APPLICABLE at either
 * size - Absolute Long has no register operand at all, the same
 * construction reason established at R0164/R0168. No sign-extension
 * either, reapplying R0168's own finding - the 32-bit address is used
 * directly at any size. CCR reuses R0146's own byte/word formula
 * unchanged. `pc += 6` at both sizes.
 *
 * **RELEASE GRANULARITY**: READ direction, both sizes bundled into
 * one Release, mirroring R0166's own precedent at Absolute Short. No
 * new ADR.
 * See releases/R0170_CPU_And_Absolute_Long_Byte_Word/specs/and_al_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_B_AL_DN_MATCH ((uint16_t)0xC039u)
#define AM_CPU_OPCODE_AND_W_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_W_AL_DN_MATCH ((uint16_t)0xC079u)

/*
 * AND.B Dn,(xxx).L / AND.W Dn,(xxx).L (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Long's own byte/word wave,
 * WRITE direction, mirroring ADD's own R0079-R0080 establishment
 * pattern at this mechanism.
 *
 * From R0170's own byte/word READ-direction `MATCH = 0xC039`/`0xC079`,
 * write is opmode `100`/`101` (`MATCH = 0xC139`/`0xC179`) via the
 * established `+0x100` write-opmode step, cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_B_DN_AL_MATCH = 0xD139` /
 * `AM_CPU_OPCODE_ADD_W_DN_AL_MATCH = 0xD179`. `MASK = 0xF1FF` for both
 * (identical to R0168's own mask, unchanged).
 *
 * Combines R0169's own extension-word-first read-modify-write ordering
 * with R0168's own single-32-bit-read, no-sign-extension address
 * computation, narrowed to byte/word width. THREE fallible Memory
 * operations per size (address-word read, destination read,
 * destination write), the read and write sharing one bounds check at
 * the same address (the "shared bounds check" finding, re-confirmed).
 * A7 ALIASING NOT APPLICABLE at either size, re-confirmed for the
 * WRITE direction too - Absolute Long has no register operand at all.
 * No sign-extension either, reapplying R0168's/R0169's own finding for
 * the WRITE direction too. CCR reuses R0147's own byte/word write-
 * direction formula unchanged. `pc += 6` at both sizes.
 *
 * **RELEASE GRANULARITY**: WRITE direction, completing Absolute
 * Long's own byte/word wave at every size and direction - the SEVENTH
 * of AND's own ten mechanisms to reach that full state. No new ADR.
 * See releases/R0171_CPU_And_Absolute_Long_Byte_Word_Write/specs/and_dn_al_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_B_DN_AL_MATCH ((uint16_t)0xC139u)
#define AM_CPU_OPCODE_AND_W_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_W_DN_AL_MATCH ((uint16_t)0xC179u)

/*
 * AND.L (d16,PC),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the EIGHTH AND addressing-mode mechanism - Program Counter
 * Indirect with Displacement, MC68000 mode 111 with register-field
 * sub-selector `010`. Mirrors MOVE's own R0053/ADD's own R0081
 * establishment pattern. Established first (and, per real MC68000
 * hardware, ONLY - see below) at `.L` size, read direction.
 *
 * Same MASK shape as R0168 (`0xF1FF`) - only the MATCH's own low 3
 * bits change from `001` to `010`. `AM_CPU_OPCODE_AND_L_PCDI_DN_MATCH
 * = 0xC0BA` (from R0168's own `0xC0B9`, continuing the identical
 * sub-mode-increments-by-1 arithmetic already confirmed at both the
 * MOVE and ADD mnemonic boundaries), cross-checked against ADD's own
 * actual `AM_CPU_OPCODE_ADD_L_PCDI_DN_MATCH = 0xD0BA` and MOVE's own
 * actual `AM_CPU_OPCODE_MOVE_L_PCDI_DN_MATCH = 0x203A`.
 *
 * The base value is the address OF THE EXTENSION WORD ITSELF -
 * `cpu->pc + 2`, the exact same address already used as the
 * extension-word READ LOCATION, now ALSO reused as the arithmetic
 * BASE - reused directly from MOVE's own R0053/ADD's own R0081
 * finding. Effective address = (cpu->pc + 2) + sign-extend(16-bit
 * displacement read from that same address). No
 * `read_address_register` call at all - the base is the program
 * counter, not any entry in `cpu->d[]`/`cpu->a[]`, a genuinely NEW
 * register role for AND (every prior AND mechanism's own base, when
 * it had one, came from the A0-A7 file).
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
 * CONSTRUCTION, re-verified fresh (not assumed) via direct inspection
 * of ADD's own R0081 finding and Musashi's own opcode table: the
 * Motorola PRM does not permit PC-relative addressing modes as a
 * destination `<ea>` for ANY instruction. Every AND addressing-mode
 * mechanism so far (R0144-R0171) established a read-direction Release
 * later mirrored by a write-direction Release - this mechanism
 * permanently BREAKS that pattern, not merely "not yet implemented."
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit displacement
 * extension word), identical to Displacement addressing's own `.L`
 * form (R0156).
 *
 * A7 ALIASING: NOT APPLICABLE, for a DIFFERENT reason than Absolute
 * Short/Long (R0164-R0171): there is no An/Dn register operand of any
 * kind - the base is the program counter itself.
 *
 * Two sequential fallible Memory reads (extension word, then
 * effective address), reapplying R0156's own two-step-fallible-read
 * discipline unchanged.
 *
 * CCR: IDENTICAL formula to R0144's own finding. No new ADR.
 * See releases/R0172_CPU_And_Pc_Relative_Displacement/specs/and_pcdi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_L_PCDI_DN_MATCH ((uint16_t)0xC0BAu)

/*
 * AND.L (d8,PC,Xn),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the NINTH AND addressing-mode mechanism - Program Counter
 * Indirect with Index (8-Bit Displacement), MC68000 mode 111 with
 * register-field sub-selector `011`. Mirrors MOVE's own R0055/ADD's
 * own R0083 establishment pattern. Established first (and, per real
 * MC68000 hardware, ONLY - see below) at `.L` size, read direction.
 *
 * Same MASK shape as R0172 (`0xF1FF`) - only the MATCH's own low 3
 * bits change from `010` to `011`. `AM_CPU_OPCODE_AND_L_PCIX_DN_MATCH
 * = 0xC0BB` (from R0172's own `0xC0BA`, continuing the identical
 * sub-mode-increments-by-1 arithmetic already confirmed at the MOVE,
 * ADD, and AND mnemonic boundaries), cross-checked against ADD's own
 * actual `AM_CPU_OPCODE_ADD_L_PCIX_DN_MATCH = 0xD0BB` and MOVE's own
 * actual PC-relative Indexed MATCH.
 *
 * *** THE BASE VALUE, reused directly from R0172's own PC-relative
 * Displacement finding (itself reused from MOVE's own R0053/ADD's own
 * R0081/R0083 findings): the base is `cpu->pc + 2`, IDENTICAL to
 * R0172's own base. Reused unchanged here rather than re-derived,
 * since this is a property of PC-relative addressing in general, not
 * specific to Displacement vs. Indexed.
 *
 * *** THE INDEX DECODE, reused directly from R0160's own Indexed
 * formula, confirmed at MOVE's own R0055/ADD's own R0083 to be decoded
 * IDENTICALLY regardless of what the base itself is (the brief
 * extension word's own sub-fields - index register type, number, W/L
 * size bit, and signed 8-bit displacement - never depend on the base
 * parameter): effective address = (cpu->pc + 2) + Xn(sign-extended per
 * its own W/L bit) + sign-extend(8-bit displacement) - R0160's own
 * three-term sum, reapplied unchanged, with `cpu->pc + 2` substituted
 * for `read_address_register(cpu, reg_an)` as the BASE.
 * `read_address_register` is NOT called for the base (the base is the
 * program counter), but IS still called for the INDEX role, exactly as
 * R0160's own handler already does - the first AND mechanism to
 * combine "no register base" with "a real register index" in one
 * handler.
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY REAL HARDWARE
 * CONSTRUCTION, re-verified fresh (not assumed) via direct inspection
 * of ADD's own R0083 finding and Musashi's own opcode table (no
 * `and ... pcix x`-shaped destination row exists anywhere): the
 * Motorola PRM does not permit PC-relative addressing modes as a
 * destination `<ea>` for ANY instruction. This mechanism shares
 * R0172's own just-confirmed finding, re-verified independently rather
 * than assumed to transfer merely because PC-relative Displacement
 * already confirmed it for AND.
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit brief extension
 * word), identical to R0160's own Indexed `.L` form and R0172's own
 * PC-relative Displacement `.L` form.
 *
 * A7 ALIASING: NOT APPLICABLE to the BASE (there is no base register
 * at all, same reason as R0172), but the INDEX register role - reused
 * from R0160 - CAN be A7, exactly as R0160's own dedicated A7-as-index
 * tests already establish; this transfers unchanged because the index
 * decode itself is unchanged.
 *
 * Two sequential fallible Memory reads (extension word, then effective
 * address), reapplying R0160's own/R0172's own two-step-fallible-read
 * discipline unchanged.
 *
 * CCR: IDENTICAL formula to R0144's own finding.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 30th
 * consecutive Release in AND's own fresh sub-streak. ADR-0005/ADR-0007
 * unaffected - combining R0160's own index-decode machinery with
 * R0172's own program-counter-as-base machinery is a data-flow-level
 * composition of two ALREADY-PROVEN mechanisms, not a new subsystem
 * relationship or dispatch shape.
 * See releases/R0173_CPU_And_Pc_Relative_Indexed/specs/and_pcix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_L_PCIX_DN_MATCH ((uint16_t)0xC0BBu)

/*
 * AND.B (d8,PC,Xn),Dn / AND.W (d8,PC,Xn),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0173's own byte/word second wave
 * for the read direction - the ONLY remaining wave for this mechanism,
 * since it has no write direction to wave either (real hardware
 * forbids PC-relative destinations for any instruction, re-confirmed
 * at R0172/R0173). Mirrors ADD's own R0084 establishment pattern at
 * the identical mechanism.
 *
 * Same MASK shape (`0xF1FF`) - opmode field's own top nibble changes:
 * `000`=byte, `001`=word (vs `010`=long, R0173), ea-mode/sub-mode stay
 * `111`/`011`. `AM_CPU_OPCODE_AND_B_PCIX_DN_MATCH = 0xC03B` (from
 * R0173's own `0xC0BB`, subtracting the `010` opmode's own `0x80`
 * contribution). `AM_CPU_OPCODE_AND_W_PCIX_DN_MATCH = 0xC07B` (word's
 * own `001` contributes `0x40`). Verified via direct bit construction,
 * cross-checked against ADD's own identical opmode-substitution step
 * (`AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH = 0xD03B`,
 * `AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH = 0xD07B`) and the cached Musashi
 * opcode-table source (the general `and 8/16 er .` catch-all rows,
 * allowed-ea legend includes lowercase `x` for PC-relative indexed at
 * both sizes too).
 *
 * Base/index formula unchanged from R0173's own `.L` finding:
 * `(cpu->pc + 2) + Xn(sign-extended per its own W/L bit) +
 * sign-extend(disp8)`. `read_address_register` is NOT called for the
 * base at any size, but IS still called for the INDEX role, exactly as
 * R0173's own `.L` finding already established.
 *
 * Re-confirmed, not assumed, via Musashi's own C decode logic that the
 * fetched value is a genuine narrow read (`m68ki_read_8`/`_16` at the
 * effective address), NOT a wider read masked down.
 *
 * CCR: R0019's own AND.B/W formula reused unchanged (N/Z data-
 * dependent, V/C unconditionally cleared, X untouched).
 *
 * PC advancement: pc += 4 at every size, identical to R0173's own `.L`
 * finding.
 *
 * TWO fallible Memory operations per size (extension word, then the
 * effective-address read) - identical shape to R0173's own `.L`-size
 * finding.
 *
 * A7 aliasing: NOT APPLICABLE to the base at either size, same reason
 * as R0173's own `.L` finding, but CAN still be the index register,
 * also unchanged.
 *
 * No adjacency hazard: re-confirmed against AND's own plain-indirect/
 * postincrement/predecrement/displacement/indexed/absolute-short/
 * absolute-long/pcdi/pcix-`.L`/Dn,Dn rows (different ea-mode,
 * sub-mode, or opmode) and MULU.W's own opmode-011 shape.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 31st
 * consecutive Release in AND's own fresh sub-streak. WITH THIS PAIR,
 * AND's own PC-Relative Indexed mechanism is 100% COMPLETE - all three
 * sizes, its own ONLY direction - the NINTH AND addressing-mode
 * mechanism to reach full completion.
 * See releases/R0174_CPU_And_Pc_Relative_Indexed_Byte_Word/specs/and_pcix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_B_PCIX_DN_MATCH ((uint16_t)0xC03Bu)
#define AM_CPU_OPCODE_AND_W_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_W_PCIX_DN_MATCH ((uint16_t)0xC07Bu)

/*
 * AND.L #imm,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the TENTH AND FINAL AND addressing-mode mechanism -
 * Immediate, MC68000 mode 111 with register-field sub-selector `100`.
 * Mirrors MOVE's own R0057/ADD's own R0085 establishment pattern.
 * Establishes the mechanism first (and, per real MC68000 hardware,
 * ONLY - see below) at `.L` size, read direction.
 *
 * Same MASK shape as R0173/R0174 (`0xF1FF`) - only the MATCH's own low
 * 3 bits change from `011` to `100`. `AM_CPU_OPCODE_AND_L_IMM_DN_MATCH
 * = 0xC0BC` (from R0173's own `0xC0BB`, continuing the
 * sub-mode-increments-by-1 arithmetic already confirmed at the MOVE,
 * ADD, and AND mnemonic boundaries). Verified via direct bit
 * construction and cross-checked against ADD's own actual
 * `AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH = 0xD0BC` and the cached Musashi
 * opcode-table source (the general `and 32 er .` catch-all row,
 * allowed-ea legend including an uppercase `I` - immediate as a legal
 * source class; unlike every prior mode-111 sub-form, there is no
 * dedicated named Musashi row for immediate at all, since the general
 * catch-all row already covers it).
 *
 * *** THE KEY FACT, reused directly from MOVE's own R0057/ADD's own
 * R0085 finding: immediate operands are NOT fetched via any
 * effective-address computation at all - the extension word(s)
 * themselves ARE the operand's own value, not an address to
 * dereference. This is the FIRST AND addressing-mode handler with only
 * ONE fallible Memory operation total (the value read itself), rather
 * than the extension-word-read-then-effective-address-read shape every
 * prior AND mode-111 sub-form has required.
 *
 * A single `am_memory_read32` call at `cpu->pc + 2` reads the full
 * 32-bit immediate value directly - reusing R0168's own already-
 * verified big-endian byte order, mirroring Absolute Long's own shape
 * exactly (though there the 32-bit value read was an ADDRESS to
 * dereference; here it directly IS the value).
 *
 * *** THIS MECHANISM HAS NO WRITE DIRECTION, BY CONSTRUCTION - for a
 * GENUINELY DIFFERENT REASON than either PC-relative mechanism
 * (R0172/R0173), re-verified fresh (not assumed) via direct inspection
 * of ADD's own R0085 finding and Musashi's own opcode table: an
 * immediate value has no address at all to write back to - the concept
 * of "AND.L Dn,#imm" is not merely forbidden by hardware convention
 * (the way PC-relative destinations are), it is not even semantically
 * well-formed (there is nothing to be an lvalue). Confirmed via
 * Musashi's own opcode table: across every AND destination row, the
 * destination spec-ea column NEVER contains `i` - immediate is
 * exclusively a source-side concept.
 *
 * PC advancement: pc += 6 (opcode word + two 16-bit immediate
 * extension words), identical to Absolute Long's own R0168 advancement
 * amount, for an unrelated reason (there the two words formed an
 * address; here they form the value itself).
 *
 * A7 ALIASING: NOT APPLICABLE, for a genuinely THIRD distinct reason in
 * AND's own history (after Absolute's "no register operand of any
 * kind" and PC-relative's "base is the program counter"): there is no
 * register operand of ANY role whatsoever, not even an index - the
 * extension words themselves ARE the value.
 *
 * ONE fallible Memory operation only (the 32-bit immediate read) - no
 * "effective address read failure" test category applies here, a
 * genuinely new test-suite shape distinct from every prior AND
 * addressing mode's own two-plus-fallible-operation shape.
 *
 * No adjacency hazard, and AND's own FIRST TEN-sibling non-collision
 * proof: re-confirmed against AND's own plain-indirect/postincrement/
 * predecrement/displacement/indexed/absolute-short/absolute-long/pcdi/
 * pcix/Dn,Dn rows (different ea-mode, sub-mode, or opmode) and MULU.W's
 * own opmode-011 shape - the final and largest non-collision proof
 * AND's own addressing-mode surface will ever require.
 *
 * CCR: IDENTICAL formula to R0144's own finding.
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5 - the 32nd
 * consecutive Release in AND's own fresh sub-streak, despite the
 * genuinely new single-fallible-operation handler shape. ADR-0005 is
 * unaffected - `am_memory_read32` is reused entirely unchanged.
 * ADR-0007 is unaffected - one more row, decoded exactly like every
 * other row. WITH THIS RELEASE, AND's own addressing-mode coverage is
 * complete at `.L` size for ALL TEN mechanisms - only the byte/word
 * Immediate wave remains before AND's own addressing-mode surface is
 * 100% closed. See
 * releases/R0175_CPU_And_Immediate/specs/and_imm_dn_semantics.md.
 */
#define AM_CPU_OPCODE_AND_L_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_L_IMM_DN_MATCH ((uint16_t)0xC0BCu)

/*
 * AND.B #imm,Dn / AND.W #imm,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): R0175's own byte/word second wave for the (only)
 * read direction. Since Immediate addressing has no write direction at
 * all (confirmed R0175), completing this Release closes AND's own
 * ENTIRE addressing-mode surface - all ten mechanisms, at every size
 * they support.
 *
 * Same MASK shape as R0175 (`0xF1FF`) - only the opmode field
 * substitution changes (byte=`000`, word=`001`, vs. `.L`'s own
 * `010`). `AM_CPU_OPCODE_AND_B_IMM_DN_MATCH = 0xC03C`,
 * `AM_CPU_OPCODE_AND_W_IMM_DN_MATCH = 0xC07C` (both from R0175's own
 * `0xC0BC`, subtracting `0x80`/`0x40` respectively) - cross-checked
 * against ADD's own actual `AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH = 0xD03C`
 * / `AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH = 0xD07C`, the identical
 * opmode-substitution step at the ADD mnemonic boundary.
 *
 * *** THE KEY FACT, re-verified fresh against ADD's own R0086 doc
 * comment and Musashi's own `m68ki_read_imm_8` (not assumed to carry
 * over merely because both are Immediate mechanisms): a byte-sized
 * immediate is read as a FULL 16-bit extension word via
 * `am_memory_read16`, then masked to its own low 8 bits - NOT a direct
 * `am_memory_read8` call, since Immediate addressing has no effective
 * address at all and real MC68000 hardware always fetches extension
 * words at full 16-bit width, never as a standalone byte. This is a
 * genuine departure from every OTHER byte-sized AND handler in this
 * project (R0146/R0150/R0154/R0158/R0162/R0166/R0170/R0174), all of
 * which call `am_memory_read8` directly at a computed effective
 * address - confirmed as the ONE genuinely new mechanism-specific fact
 * this byte-sized wave introduces, reusing ADD's own R0086/MOVE's own
 * R0058 finding directly per the "reuse across mnemonic boundary"
 * pattern.
 *
 * The WORD form needs no such adjustment: `am_memory_read16` reads the
 * full 16-bit value directly, exactly as R0175's own `.L` form reads
 * its own 32-bit value directly.
 *
 * PC advancement: pc += 4 for BOTH sizes (opcode word + one 16-bit
 * immediate extension word) - re-confirmed fresh, not assumed from
 * R0175's own `.L`-size `pc += 6` (two extension words), matching
 * ADD's own R0086/MOVE's own R0058 finding exactly.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as R0175 -
 * no register operand of any role whatsoever, re-confirmed at these
 * narrower sizes.
 *
 * ONE fallible Memory operation only, at each size - re-confirmed
 * fresh: the "effective address read failure" test category still
 * does not apply, since there is still no effective address at either
 * size.
 *
 * No adjacency hazard, and the project's FINAL non-collision proof for
 * AND's own addressing-mode surface, against the byte/word-READ
 * sibling set: source-mode-111/register-100 is distinct from every
 * other mode-111 sub-form's own byte/word rows (Absolute Short R0166,
 * Absolute Long R0170, PC-relative Displacement (no byte/word wave -
 * see R0172), PC-relative Indexed R0174), every mode-2-through-6
 * byte/word row, Dn,Dn (R0019), and MULU.W's own opmode-011 shape -
 * the last non-collision proof AND's own addressing-mode surface will
 * ever require.
 *
 * CCR: R0019's own AND.B/W formula reused unchanged (N/Z data-
 * dependent, V/C unconditionally cleared, X untouched).
 *
 * NO NEW ADR: reasoned fresh against Manifest Sec 7.5, despite the
 * genuinely new byte-read-width fact - the 33rd consecutive Release in
 * AND's own fresh sub-streak. Reading a 16-bit word and masking it
 * (rather than reading an 8-bit value directly) is instruction
 * semantics specific to how real MC68000 hardware fetches extension
 * words, not a new CPU-Memory interaction shape (ADR-0005, still just
 * `am_memory_read16`) or dispatch mechanism (ADR-0007, still one more
 * linearly-scanned row). WITH THIS RELEASE, AND'S OWN ADDRESSING-MODE
 * SURFACE IS 100% COMPLETE - all ten mechanisms, every size each
 * supports. See
 * releases/R0176_CPU_And_Immediate_Byte_Word/specs/and_imm_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_AND_B_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_B_IMM_DN_MATCH ((uint16_t)0xC03Cu)
#define AM_CPU_OPCODE_AND_W_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_AND_W_IMM_DN_MATCH ((uint16_t)0xC07Cu)

/*
 * OR.L (An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): OR's own FIRST addressing-mode mechanism, Address Register
 * Indirect, mirroring AND's own R0144/ADD's own R0059/SUB's own
 * R0087/CMP's own R0124 establishment pattern for this same mechanism.
 * This Release covers OR's own forward READ-direction form
 * specifically (`Dn = Dn | <ea>`, source in `<ea>`, destination in
 * `Dn`) - the SAME direction AND's/ADD's/SUB's/CMP's own respective
 * R0144/R0059/R0087/R0124 each opened with. OR's own eventual
 * WRITE-direction mirror (`<ea> = <ea> | Dn`) is a later Release in
 * this same mechanism's own two-Release read-then-write pattern
 * (matching AND's/ADD's/SUB's own establishment sequence), not this
 * one.
 *
 * Same `0xF1F8` MASK shape as every prior `<ea>` mechanism. `MATCH =
 * 0x8090`, from OR.L Dn,Dn's own `0x8080` (R0016) via the same `+0x10`
 * mode-000-to-mode-010 step AND's own R0144 (`0xC080` -> `0xC090`) and
 * ADD's own R0059 (`0xD080` -> `0xD090`) both used - re-derived fresh
 * from OR's own actual base value, not assumed from AND's/ADD's own
 * numeric result.
 *
 * `handle_or_l_ai_dn` reads the 32-bit value at the address held in
 * the source address register (`read_address_register`, reused
 * unchanged), ORs it into the destination data register, and stores
 * the result. ONE fallible Memory operation (no extension word at
 * this mechanism, confirmed by direct inspection of AND's own
 * `handle_and_l_ai_dn`). CCR reuses OR.L Dn,Dn's own R0016 formula
 * unchanged (N/Z from result, V/C unconditionally cleared, X never
 * touched - OR is a logical, not arithmetic, instruction, sharing
 * AND's own defining CCR shape). A7 aliasing NOT APPLICABLE at Address
 * Register Indirect (no auto-modify side effect at this mechanism,
 * reused from MOVE's own R0027/ADD's own R0059/SUB's own R0087/CMP's
 * own R0124/AND's own R0144 finding). `pc += 2`. No new ADR.
 * See releases/R0177_CPU_Or_Address_Register_Indirect/specs/or_ai_dn_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_L_AI_DN_MATCH ((uint16_t)0x8090u)

/*
 * OR.L Dn,(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of OR.L (An),Dn (R0177),
 * mirroring AND's own R0145/ADD's own R0060/SUB's own R0088
 * establishment pattern.
 *
 * `MATCH = 0x8190`, from OR.L (An),Dn's own R0177 `0x8090` via the
 * same `+0x100` read-to-write opmode step (opmode `000` -> `100`)
 * AND's own R0144->R0145 (`0xC090` -> `0xC190`) used - re-derived
 * fresh from OR's own actual R0177 value.
 *
 * READ-MODIFY-WRITE, confirmed by direct inspection of AND's own
 * `handle_and_l_dn_ai`: TWO fallible Memory operations - read the OLD
 * value at `<ea>` first, compute `Dn | old_value`, THEN write the
 * result back to the SAME address. If either operation fails, `Dn`
 * itself remains completely untouched (the destination write failing
 * must not have already mutated `Dn`). This is the first genuine
 * implementation spot-check of OR's own read-modify-write shape,
 * already pre-confirmed via Musashi at R0124's own Gate 0 (`res = DX |
 * m68ki_read_32(ea); ... m68ki_write_32(ea, res)`).
 *
 * CCR reuses OR.L (An),Dn's own R0177 formula unchanged (N/Z from
 * result, V/C unconditionally cleared, X never touched). A7 aliasing
 * NOT APPLICABLE (no auto-modify at Address Register Indirect,
 * regardless of direction) - re-confirmed for the WRITE direction too,
 * not assumed to transfer automatically from R0177's own source-role
 * finding. `pc += 2`. No new ADR.
 * See releases/R0178_CPU_Or_Address_Register_Indirect_Write/specs/or_dn_ai_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_L_DN_AI_MATCH ((uint16_t)0x8190u)

/*
 * OR.B (An),Dn, OR.W (An),Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own byte/word wave,
 * READ direction, mirroring AND's own R0146 establishment pattern for
 * this same mechanism.
 *
 * From OR.L (An),Dn's own R0177 `MATCH = 0x8090`, byte is opmode `000`
 * (`MATCH = 0x8010`, step `-0x80`) and word is opmode `001` (`MATCH =
 * 0x8050`, step `-0x40`) - cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_B_AI_DN_MATCH = 0xC010` /
 * `AM_CPU_OPCODE_AND_W_AI_DN_MATCH = 0xC050`, the identical
 * opmode-substitution step at the AND mnemonic boundary.
 *
 * `handle_or_b_ai_dn`/`handle_or_w_ai_dn` narrow R0177's own
 * address-computation shape to byte/word reads, combined with OR's own
 * forward-role, fixed-V/C-clear, X-untouched CCR shape at each width.
 * ONE fallible Memory operation per size. A7 aliasing NOT APPLICABLE
 * for auto-modify (there is none at this mechanism), but APPLICABLE at
 * the source role itself - re-confirmed at each size (byte tests
 * usp/user-mode, word tests ssp/supervisor-mode, splitting coverage
 * rather than duplicating both cases at both sizes, matching AND's own
 * R0146 convention). `pc += 2` at both sizes. Bundled into ONE Release
 * for the READ direction, matching AND's own R0146/ADD's own R0061/
 * SUB's own R0089 bundling choice (the write-direction byte/word wave
 * is a separate later Release). No new ADR.
 * See releases/R0179_CPU_Or_Address_Register_Indirect_Byte_Word/specs/or_ai_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_B_AI_DN_MATCH ((uint16_t)0x8010u)
#define AM_CPU_OPCODE_OR_W_AI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_W_AI_DN_MATCH ((uint16_t)0x8050u)

/*
 * OR.B Dn,(An), OR.W Dn,(An) (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own byte/word wave,
 * WRITE direction, mirroring AND's own R0147 establishment pattern.
 * Completes Address Register Indirect at every size and direction -
 * the FIRST of OR's own ten mechanisms fully done.
 *
 * From OR.L Dn,(An)'s own R0178 `MATCH = 0x8190`, byte is opmode `100`
 * (`MATCH = 0x8110`, step `-0x80`) and word is opmode `101` (`MATCH =
 * 0x8150`, step `-0x40`) - cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_B_DN_AI_MATCH = 0xC110` /
 * `AM_CPU_OPCODE_AND_W_DN_AI_MATCH = 0xC150`, the identical
 * opmode-substitution step at the AND mnemonic boundary.
 *
 * `handle_or_b_dn_ai`/`handle_or_w_dn_ai` narrow R0178's own
 * read-modify-write shape to byte/word: `am_memory_read8`/`read16`
 * then `am_memory_write8`/`write16` at the same address - the narrow
 * write functions naturally touch only their own width, so no manual
 * "preserve the untouched bytes" logic is needed (confirmed by direct
 * inspection of AND's own `handle_and_b_dn_ai`). TWO fallible Memory
 * operations per size, same shared-bounds-check behavior as R0178's
 * own `.L`-size finding. CCR reuses R0178's own formula unchanged. A7
 * aliasing NOT APPLICABLE. `pc += 2` at both sizes. No new ADR.
 * See releases/R0180_CPU_Or_Address_Register_Indirect_Write_Byte_Word/specs/or_dn_ai_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_B_DN_AI_MATCH ((uint16_t)0x8110u)
#define AM_CPU_OPCODE_OR_W_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_W_DN_AI_MATCH ((uint16_t)0x8150u)

/*
 * OR.L (An)+,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): OR's own SECOND addressing-mode mechanism, Postincrement,
 * READ direction, mirroring AND's own R0148 establishment pattern.
 *
 * From OR.L (An),Dn's own R0177 `MATCH = 0x8090`, Postincrement is
 * ea-mode `011` (`+0x08` step from Address Register Indirect's own
 * `010`). `MATCH = 0x8098`, cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_L_PI_DN_MATCH = 0xC098` (from its own `0xC090`,
 * the identical step).
 *
 * READ-THEN-INCREMENT ordering, confirmed by direct inspection of
 * AND's own `handle_and_l_pi_dn`: the source is read at the
 * PRE-increment address FIRST; only on a successful read is the
 * address register incremented by 4 (the `.L` operand's own width).
 * A failed read leaves the address register completely untouched. ONE
 * fallible Memory operation. A7 stack-alignment increment exception
 * NOT APPLICABLE at `.L` size (the `+2`/`-2` A7 exception only matters
 * for byte-size Postincrement/Predecrement) - A7 register aliasing
 * itself is still fully applicable and tested in both privilege modes.
 * CCR reuses OR.L (An),Dn's own R0177 formula unchanged. `pc += 2`. No
 * new ADR.
 * See releases/R0181_CPU_Or_Postincrement/specs/or_pi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_L_PI_DN_MATCH ((uint16_t)0x8098u)

/*
 * OR.L Dn,(An)+ (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of OR.L (An)+,Dn (R0181),
 * mirroring AND's own R0149 establishment pattern.
 *
 * `MATCH = 0x8198`, from OR.L Dn,(An)'s own R0178 `0x8190` via the
 * same ea-mode `011` `+0x08` step AND's own R0145->R0149
 * (`0xC190` -> `0xC198`) used - re-derived fresh from OR's own actual
 * R0178 value.
 *
 * READ-MODIFY-WRITE THEN INCREMENT, confirmed by direct inspection of
 * AND's own `handle_and_l_dn_pi`: read the old value at the
 * PRE-increment address, compute the OR result, write it back to that
 * SAME pre-increment address, THEN increment the address register by
 * 4 - only after a successful write. If the read or the write fails,
 * the address register remains completely untouched.
 *
 * CCR reuses OR.L Dn,(An)'s own R0178 formula unchanged. A7 exception
 * NOT APPLICABLE at `.L` size, same as R0181's own finding. `pc += 2`.
 * No new ADR.
 * See releases/R0182_CPU_Or_Postincrement_Write/specs/or_dn_pi_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_L_DN_PI_MATCH ((uint16_t)0x8198u)

/*
 * OR.B (An)+,Dn / OR.W (An)+,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): Postincrement's own byte/word wave, READ
 * direction, mirroring AND's own R0150 establishment pattern at this
 * mechanism.
 *
 * From R0181's own `.L` `MATCH = 0x8098`, byte is opmode `000`
 * (`MATCH = 0x8018`) and word is opmode `001` (`MATCH = 0x8058`) -
 * the established mode-2-6 opmode step, cross-checked against AND's
 * own actual `AM_CPU_OPCODE_AND_B_PI_DN_MATCH = 0xC018` /
 * `AM_CPU_OPCODE_AND_W_PI_DN_MATCH = 0xC058`.
 *
 * Combines R0179's own narrow-read, two-sided partial-width OR idiom
 * (destination upper bits preserved) with R0181's own read-then-
 * increment Postincrement ordering, including the byte-size A7
 * stack-alignment exception (`postincrement_byte_amount`, advance by
 * 2 not 1 for A7, re-confirmed independently at this mechanism for
 * OR). ONE fallible Memory operation per size. CCR reuses R0179's own
 * byte/word formula unchanged. `pc += 2` at both sizes. No new ADR.
 * See releases/R0183_CPU_Or_Postincrement_Byte_Word/specs/or_pi_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_B_PI_DN_MATCH ((uint16_t)0x8018u)
#define AM_CPU_OPCODE_OR_W_PI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_W_PI_DN_MATCH ((uint16_t)0x8058u)

/*
 * OR.B Dn,(An)+ / OR.W Dn,(An)+ (Motorola MC68000 Family Programmer's
 * Reference Manual): Postincrement's own byte/word wave, WRITE
 * direction, the mirror of R0183, mirroring AND's own R0151
 * write-direction counterpart at this mechanism.
 *
 * From R0182's own `.L` `MATCH = 0x8198`, byte is opmode `100`
 * (`MATCH = 0x8118`) and word is opmode `101` (`MATCH = 0x8158`) -
 * the established mode-2-6 opmode step, cross-checked against AND's
 * own actual `AM_CPU_OPCODE_AND_B_DN_PI_MATCH = 0xC118` /
 * `AM_CPU_OPCODE_AND_W_DN_PI_MATCH = 0xC158`.
 *
 * READ-MODIFY-WRITE THEN INCREMENT, confirmed by direct inspection of
 * AND's own `handle_and_b_dn_pi`/`handle_and_w_dn_pi`: read the old
 * value at the PRE-increment address, compute the OR result, write it
 * back to that SAME pre-increment address, THEN increment the address
 * register - only after a successful write. The byte-size A7
 * stack-alignment exception (`postincrement_byte_amount`) applies
 * identically to the WRITE direction, re-verified fresh for OR by
 * direct inspection of AND's own handler, not merely assumed to
 * transfer from R0183's own READ-direction finding. Word size has no
 * such exception at either direction. TWO fallible Memory operations
 * per size, sharing one bounds check at the same address (the "shared
 * bounds check" finding first established at R0178, re-confirmed at
 * R0180/R0182).
 *
 * CCR reuses R0180's own byte/word write-direction formula unchanged.
 * `pc += 2` at both sizes. No new ADR.
 * See releases/R0184_CPU_Or_Postincrement_Write_Byte_Word/specs/or_dn_pi_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_B_DN_PI_MATCH ((uint16_t)0x8118u)
#define AM_CPU_OPCODE_OR_W_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_W_DN_PI_MATCH ((uint16_t)0x8158u)

/*
 * OR.L -(An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): OR's own THIRD addressing-mode mechanism, Predecrement,
 * mirroring AND's own R0152 establishment pattern (itself mirroring
 * ADD's own R0066/SUB's own R0095/CMP's own R0128).
 *
 * `MATCH = 0x80A0`, from OR.L (An),Dn's own R0177 `0x8090` via the
 * ea-mode `010` -> `100` step, cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_L_PD_DN_MATCH = 0xC0A0` (from `0xC090`).
 *
 * DECREMENT-THEN-READ ordering, confirmed by direct inspection of
 * AND's own `handle_and_l_pd_dn`: the decrement is computed FIRST into
 * a local, the read happens at the NEW (post-decrement) address, and
 * the address-register write is committed ONLY on a successful read -
 * the OPPOSITE ordering from Postincrement's own read-then-modify,
 * independently re-confirmed for OR (not assumed symmetric merely
 * because AND's/CMP's own findings already established it). ONE
 * fallible Memory operation. A7 aliasing applicable, decrement reaches
 * usp/ssp itself.
 *
 * CCR reuses OR.L (An),Dn's own R0177 formula unchanged. `pc += 2`.
 * No new ADR.
 * See releases/R0185_CPU_Or_Predecrement/specs/or_pd_dn_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_L_PD_DN_MATCH ((uint16_t)0x80A0u)

/*
 * OR.L Dn,-(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of OR.L -(An),Dn (R0185),
 * mirroring AND's own R0153 establishment pattern.
 *
 * `MATCH = 0x81A0`, from R0185's own `0x80A0` via the established
 * `+0x100` write-opmode step, cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_L_DN_PD_MATCH = 0xC1A0` (from `0xC0A0`).
 *
 * DECREMENT-THEN-READ-MODIFY-WRITE, confirmed by direct inspection of
 * AND's own `handle_and_l_dn_pd`: the decrement is computed FIRST into
 * a local, the read AND the write both happen at that SAME new
 * (post-decrement) address, and the address-register write is
 * committed ONLY after a successful WRITE (not merely after the read,
 * unlike the read-only direction) - if either the read or the write
 * fails, the address register remains completely untouched.
 *
 * TWO fallible Memory operations, sharing one bounds check at the same
 * address (the "shared bounds check" finding first established at
 * R0178, re-confirmed at R0180/R0182/R0184). CCR reuses OR.L
 * Dn,(An)'s own R0178 write-direction formula unchanged. A7 aliasing
 * applicable, decrement reaches usp/ssp itself. `pc += 2`. No new ADR.
 * See releases/R0186_CPU_Or_Predecrement_Write/specs/or_dn_pd_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_L_DN_PD_MATCH ((uint16_t)0x81A0u)

/*
 * OR.B -(An),Dn / OR.W -(An),Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): Predecrement's own byte/word wave, READ
 * direction, mirroring AND's own R0154 establishment pattern at this
 * mechanism.
 *
 * From R0185's own `.L` `MATCH = 0x80A0`, byte is opmode `000`
 * (`MATCH = 0x8020`) and word is opmode `001` (`MATCH = 0x8060`) -
 * the established mode-2-6 opmode step, cross-checked against AND's
 * own actual `AM_CPU_OPCODE_AND_B_PD_DN_MATCH = 0xC020` /
 * `AM_CPU_OPCODE_AND_W_PD_DN_MATCH = 0xC060`.
 *
 * Combines R0179's own narrow-read, two-sided partial-width OR idiom
 * (destination upper bits preserved) with R0185's own decrement-then-
 * read Predecrement ordering, including the byte-size A7 stack-
 * alignment exception (`predecrement_byte_amount`, decrement by 2 not
 * 1 for A7) - re-verified fresh for OR by direct inspection of AND's
 * own `handle_and_b_pd_dn`, not assumed merely because AND already
 * reused it. ONE fallible Memory operation per size. CCR reuses
 * R0179's own byte/word formula unchanged. `pc += 2` at both sizes.
 *
 * **RELEASE GRANULARITY**: READ direction only - following OR's own
 * established split-by-direction convention (R0179/R0180, R0183/
 * R0184), mirroring AND's own R0154 bundling of both sizes into one
 * Release for this direction. No new ADR.
 * See releases/R0187_CPU_Or_Predecrement_Byte_Word/specs/or_pd_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_B_PD_DN_MATCH ((uint16_t)0x8020u)
#define AM_CPU_OPCODE_OR_W_PD_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_W_PD_DN_MATCH ((uint16_t)0x8060u)

/*
 * OR.B Dn,-(An) / OR.W Dn,-(An) (Motorola MC68000 Family Programmer's
 * Reference Manual): Predecrement's own byte/word wave, WRITE
 * direction, mirroring AND's own R0155 establishment pattern.
 *
 * From R0187's own byte/word read-direction `MATCH = 0x8020`/`0x8060`,
 * the write direction is at the established `+0x100` opmode step
 * (`MATCH = 0x8120`/`0x8160`), cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_B_DN_PD_MATCH = 0xC120` /
 * `AM_CPU_OPCODE_AND_W_DN_PD_MATCH = 0xC160`.
 *
 * DECREMENT-THEN-READ-MODIFY-WRITE at narrow width, confirmed by
 * direct inspection of AND's own `handle_and_b_dn_pd`/
 * `handle_and_w_dn_pd`: combines R0186's own `.L`-size decrement-
 * then-read-modify-write ordering with R0180's own narrow-width
 * write-direction idiom. The byte-size A7 stack-alignment exception
 * (`predecrement_byte_amount`) applies identically to the WRITE
 * direction, re-verified fresh for OR by direct inspection of AND's
 * own handler - not merely assumed to transfer from R0187's own
 * READ-direction finding. Word size has no such exception at either
 * direction. TWO fallible Memory operations per size, sharing one
 * bounds check at the same address (the "shared bounds check"
 * finding, re-confirmed).
 *
 * CCR reuses R0180's own byte/word write-direction formula unchanged.
 * `pc += 2` at both sizes. No new ADR.
 * See releases/R0188_CPU_Or_Predecrement_Write_Byte_Word/specs/or_dn_pd_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_B_DN_PD_MATCH ((uint16_t)0x8120u)
#define AM_CPU_OPCODE_OR_W_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_W_DN_PD_MATCH ((uint16_t)0x8160u)

/*
 * OR.L (d16,An),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): OR's own FOURTH addressing-mode mechanism, Displacement,
 * mirroring AND's own R0156 establishment pattern (itself mirroring
 * ADD's own R0069/SUB's own R0099/CMP's own R0130).
 *
 * `MATCH = 0x80A8`, from OR.L (An),Dn's own R0177 `0x8090` via the
 * ea-mode `010` -> `101` step (`+0x18`), cross-checked against AND's
 * own actual `AM_CPU_OPCODE_AND_L_DI_DN_MATCH = 0xC0A8` (from
 * `0xC090`).
 *
 * *** OR's own FIRST mechanism with an extension word. *** Confirmed
 * by direct inspection of AND's own `handle_and_l_di_dn`: the 16-bit
 * displacement extension word is read FIRST, at `pc+2`, sign-extended
 * to 32 bits; the effective address is `An + displacement`; only THEN
 * is the destination read. TWO fallible Memory operations (extension
 * word, then effective address) - on EITHER failure, `pc` is NOT
 * advanced. No A7 exception (no auto-modify side effect).
 *
 * CCR reuses OR.L (An),Dn's own R0177 formula unchanged. `pc += 4`
 * for the FIRST time for OR (opcode word + one 16-bit extension
 * word). No new ADR.
 * See releases/R0189_CPU_Or_Displacement/specs/or_di_dn_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_L_DI_DN_MATCH ((uint16_t)0x80A8u)

/*
 * OR.L Dn,(d16,An) (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of OR.L (d16,An),Dn (R0189),
 * mirroring AND's own R0157 establishment pattern.
 *
 * `MATCH = 0x81A8`, from R0189's own `0x80A8` via the established
 * `+0x100` write-opmode step, cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_L_DN_DI_MATCH = 0xC1A8` (from `0xC0A8`).
 *
 * EXTENSION-WORD-FIRST READ-MODIFY-WRITE, confirmed by direct
 * inspection of AND's own `handle_and_l_dn_di`: the extension word is
 * read FIRST (fallible operation #1), the effective address is
 * computed, THEN the destination is read (fallible operation #2) and
 * written (fallible operation #3) at that same address. *** THREE
 * FALLIBLE MEMORY OPERATIONS - A GENUINELY NEW COUNT FOR OR ***,
 * different from every prior mechanism's own two-operation write
 * shape (Address Register Indirect/Postincrement/Predecrement write
 * directions all had exactly two). On ANY failure, `cpu` is completely
 * unmodified and `pc` is NOT advanced.
 *
 * CCR reuses OR.L Dn,(An)'s own R0178 write-direction formula
 * unchanged. No A7 exception. `pc += 4`. No new ADR.
 * See releases/R0190_CPU_Or_Displacement_Write/specs/or_dn_di_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_L_DN_DI_MATCH ((uint16_t)0x81A8u)

/*
 * OR.B (d16,An),Dn / OR.W (d16,An),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Displacement's own byte/word wave,
 * READ direction, mirroring AND's own R0158 establishment pattern at
 * this mechanism.
 *
 * From R0189's own `.L` `MATCH = 0x80A8`, byte is opmode `000`
 * (`MATCH = 0x8028`) and word is opmode `001` (`MATCH = 0x8068`) -
 * the established mode-2-6 opmode step, cross-checked against AND's
 * own actual `AM_CPU_OPCODE_AND_B_DI_DN_MATCH = 0xC028` /
 * `AM_CPU_OPCODE_AND_W_DI_DN_MATCH = 0xC068`.
 *
 * Combines R0179's own narrow-read, two-sided partial-width OR idiom
 * with R0189's own extension-word-first Displacement address-
 * computation shape. TWO fallible Memory operations per size
 * (extension word, effective address). NO A7 exception at either
 * size - Displacement has no auto-modify side effect at all. CCR
 * reuses R0179's own byte/word formula unchanged. `pc += 4` at both
 * sizes.
 *
 * **RELEASE GRANULARITY**: READ direction only - following OR's own
 * established split-by-direction convention, mirroring AND's own
 * R0158 bundling of both sizes into one Release for this direction.
 * No new ADR.
 * See releases/R0191_CPU_Or_Displacement_Byte_Word/specs/or_di_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_B_DI_DN_MATCH ((uint16_t)0x8028u)
#define AM_CPU_OPCODE_OR_W_DI_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_W_DI_DN_MATCH ((uint16_t)0x8068u)

/*
 * OR.B Dn,(d16,An) / OR.W Dn,(d16,An) (Motorola MC68000 Family
 * Programmer's Reference Manual): Displacement's own byte/word wave,
 * WRITE direction, mirroring AND's own R0159 establishment pattern.
 *
 * From R0191's own byte/word read-direction `MATCH = 0x8028`/`0x8068`,
 * the write direction is at the established `+0x100` opmode step
 * (`MATCH = 0x8128`/`0x8168`), cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_B_DN_DI_MATCH = 0xC128` /
 * `AM_CPU_OPCODE_AND_W_DN_DI_MATCH = 0xC168`.
 *
 * EXTENSION-WORD-FIRST READ-MODIFY-WRITE at narrow width, confirmed by
 * direct inspection of AND's own `handle_and_b_dn_di`/
 * `handle_and_w_dn_di`: combines R0190's own `.L`-size three-fallible-
 * operation shape (extension word, destination read, destination
 * write) with R0180's own narrow-width write-direction idiom. NO A7
 * exception at either size, re-verified fresh for OR's own write
 * direction by direct inspection of AND's own handler.
 *
 * CCR reuses R0180's own byte/word write-direction formula unchanged.
 * `pc += 4` at both sizes. No new ADR.
 * See releases/R0192_CPU_Or_Displacement_Write_Byte_Word/specs/or_dn_di_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_B_DN_DI_MATCH ((uint16_t)0x8128u)
#define AM_CPU_OPCODE_OR_W_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_W_DN_DI_MATCH ((uint16_t)0x8168u)

/*
 * OR.L (d8,An,Xn),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): OR's own FIFTH addressing-mode mechanism, Indexed,
 * mirroring AND's own R0160 establishment pattern (itself mirroring
 * ADD's own R0072/SUB's own R0105/CMP's own R0132).
 *
 * `MATCH = 0x80B0`, from OR.L (An),Dn's own R0177 `0x8090` via the
 * ea-mode `010` -> `110` step (`+0x20`), cross-checked against AND's
 * own actual `AM_CPU_OPCODE_AND_L_IX_DN_MATCH = 0xC0B0` (from
 * `0xC090`).
 *
 * Reuses MOVE's/ADD's/SUB's/CMP's/AND's own brief-extension-word
 * index-decode formula unchanged, confirmed by direct inspection of
 * AND's own `handle_and_l_ix_dn`: bit 15 = index type (0=Dn, 1=An),
 * bits 14-12 = index register, bit 11 = index size (0=word
 * sign-extended, 1=long), bits 7-0 = 8-bit signed displacement;
 * effective address = base + index(sign-extended per its own size
 * bit) + displacement. `read_address_register` reused for both the
 * base AND the index role. TWO fallible Memory operations (extension
 * word, effective address). A7 aliasing NOT APPLICABLE to the base
 * (no auto-modify); APPLICABLE to the index role.
 *
 * CCR reuses OR.L (An),Dn's own R0177 formula unchanged. `pc += 4`.
 * No new ADR.
 * See releases/R0193_CPU_Or_Indexed/specs/or_ix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_L_IX_DN_MATCH ((uint16_t)0x80B0u)

/*
 * OR.L Dn,(d8,An,Xn) (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of OR.L (d8,An,Xn),Dn (R0193),
 * mirroring AND's own R0161 establishment pattern.
 *
 * `MATCH = 0x81B0`, from R0193's own `0x80B0` via the established
 * `+0x100` write-opmode step, cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_L_DN_IX_MATCH = 0xC1B0` (from `0xC0B0`).
 *
 * Combines R0190's own `.L`-size three-fallible-operation extension-
 * word-first read-modify-write shape with R0193's own brief-
 * extension-word index-decode formula, confirmed by direct inspection
 * of AND's own `handle_and_l_dn_ix`. THREE fallible Memory operations
 * (extension word, destination read, destination write), the read and
 * write sharing one bounds check at the same address (the "shared
 * bounds check" finding, re-confirmed). A7 aliasing NOT APPLICABLE to
 * the base role; APPLICABLE to the index role, re-confirmed
 * independently for the WRITE direction too.
 *
 * CCR reuses OR.L Dn,(An)'s own R0178 write-direction formula
 * unchanged. `pc += 4`. No new ADR.
 * See releases/R0194_CPU_Or_Indexed_Write/specs/or_dn_ix_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_L_DN_IX_MATCH ((uint16_t)0x81B0u)

/*
 * OR.B (d8,An,Xn),Dn / OR.W (d8,An,Xn),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Indexed's own byte/word wave, READ
 * direction, mirroring AND's own R0162 establishment pattern.
 *
 * From R0193's own `.L` `MATCH = 0x80B0`, byte is opmode `000`
 * (`MATCH = 0x8030`) and word is opmode `001` (`MATCH = 0x8070`) -
 * the established mode-2-6 opmode step, cross-checked against AND's
 * own actual `AM_CPU_OPCODE_AND_B_IX_DN_MATCH = 0xC030` /
 * `AM_CPU_OPCODE_AND_W_IX_DN_MATCH = 0xC070`.
 *
 * Combines R0179's own narrow-read, two-sided partial-width OR idiom
 * with R0193's own brief-extension-word index-decode address-
 * computation shape. TWO fallible Memory operations per size
 * (extension word, effective address). NO A7 exception at either
 * size, for either the base or the index role - Indexed has no
 * auto-modify side effect at all, re-confirmed explicitly for OR per
 * AND's own R0162 finding. CCR reuses R0019's own byte/word formula
 * unchanged. `pc += 4` at both sizes.
 *
 * **RELEASE GRANULARITY**: READ direction only - following AND's own
 * established split-by-direction convention (R0146/R0147, R0150/
 * R0151, R0154/R0155, R0158/R0159, R0162/R0163) and OR's own already-
 * established precedent (R0183/R0184, R0187/R0188, R0191/R0192), NOT
 * ADD's own R0074 single-Release bundling. No new ADR.
 * See releases/R0195_CPU_Or_Indexed_Byte_Word/specs/or_ix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_B_IX_DN_MATCH ((uint16_t)0x8030u)
#define AM_CPU_OPCODE_OR_W_IX_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_W_IX_DN_MATCH ((uint16_t)0x8070u)

/*
 * OR.B Dn,(d8,An,Xn) / OR.W Dn,(d8,An,Xn) (Motorola MC68000 Family
 * Programmer's Reference Manual): Indexed's own byte/word wave, WRITE
 * direction, mirroring AND's own R0163 establishment pattern, closing
 * Indexed entirely at every size and direction.
 *
 * From R0195's own byte/word READ-direction `MATCH = 0x8030`/`0x8070`,
 * write is opmode `100`/`101` (`MATCH = 0x8130`/`0x8170`) via the
 * established `+0x100` write-opmode step, cross-checked against AND's
 * own actual `AM_CPU_OPCODE_AND_B_DN_IX_MATCH = 0xC130` /
 * `AM_CPU_OPCODE_AND_W_DN_IX_MATCH = 0xC170`.
 *
 * Combines R0192's own byte/word write-direction narrow read-modify-
 * write idiom with R0193's own brief-extension-word index-decode
 * address-computation shape. THREE fallible Memory operations per
 * size (extension word, destination read, destination write), the
 * read and write sharing one bounds check at the same address (the
 * "shared bounds check" finding, re-confirmed). NO A7 exception at
 * either size, for either the base or the index role - Indexed has no
 * auto-modify side effect at all, re-confirmed explicitly for the
 * WRITE direction too, per AND's own R0163 finding. CCR reuses
 * R0180's own byte/word write-direction formula unchanged. `pc += 4`
 * at both sizes.
 *
 * **RELEASE GRANULARITY**: WRITE direction, completing Indexed's own
 * byte/word wave at every size and direction - the FIFTH of OR's own
 * ten mechanisms to reach that full state - following OR's own
 * established split-by-direction convention. No new ADR.
 * See releases/R0196_CPU_Or_Indexed_Byte_Word_Write/specs/or_dn_ix_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_B_DN_IX_MATCH ((uint16_t)0x8130u)
#define AM_CPU_OPCODE_OR_W_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_OR_W_DN_IX_MATCH ((uint16_t)0x8170u)

/*
 * OR.L (xxx).W,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): OR's own SIXTH addressing-mode mechanism, Absolute Short,
 * mirroring AND's own R0164 establishment pattern (itself mirroring
 * MOVE's own R0045/ADD's own R0075).
 *
 * Deliberately scoped to `.L` only, read direction only. THE FIRST OR
 * MECHANISM LIVING IN MC68000 ADDRESSING MODE 111 (the "extended"
 * mode).
 *
 * *** A NEW MASK SHAPE: unlike every prior OR addressing-mode row
 * (ea-mode 010 through 110), whose own low 3 bits (the An/Xn register
 * field) were always WILDCARDED, this mode's own low 3 bits are a
 * SUB-MODE SELECTOR (000 = absolute short, 001 = absolute long,
 * 010/011 = PC-relative forms, 100 = immediate) - a FIXED part of the
 * pattern, not a variable register - re-verified fresh via direct
 * inspection of AND's own R0164 finding rather than assumed to
 * transfer merely because both are AND/OR. `AM_CPU_OPCODE_OR_L_AW_DN_MASK
 * = 0xF1FF` (not `0xF1F8` - the low 3 bits are now FIXED). From
 * R0177's own baseline `MATCH = 0x8090` (ea-mode 010), Absolute Short
 * is ea-mode 111, sub-mode 000: `AM_CPU_OPCODE_OR_L_AW_DN_MATCH =
 * 0x80B8` (opmode 010 unchanged, `+0x28` from the ea-mode step),
 * cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_L_AW_DN_MATCH = 0xC0B8`.
 *
 * Effective address = sign-extend(16-bit extension word) to 32 bits -
 * reused unchanged from MOVE's own R0045/ADD's own R0075/AND's own
 * R0164 finding. No `read_address_register` call at all - the first
 * OR addressing-mode handler with zero register reads for its own
 * address computation.
 *
 * A7 ALIASING: NOT APPLICABLE. This is the first OR addressing mode
 * where this is true by construction (no register operand at all), a
 * THIRD distinct reason (after "no auto-modify" for Displacement/
 * Indexed) for A7-independence, reused from AND's own R0164 finding.
 *
 * Two sequential fallible Memory reads (extension word, then
 * effective address), reapplying R0189's own two-step-fallible-read
 * discipline unchanged.
 *
 * CCR: IDENTICAL formula to R0177's own finding (N/Z data-dependent,
 * V/C unconditionally cleared, X never touched).
 *
 * PC advancement: pc += 4 (opcode word + one 16-bit extension word).
 *
 * No adjacency hazard: re-confirmed against OR's own Address Register
 * Indirect/Postincrement/Predecrement/Displacement/Indexed/Dn,Dn rows
 * (different ea-mode or opmode) and DIVU.W's own opmode-011 shape -
 * OR's own FIRST SIX-sibling non-collision proof.
 *
 * No new ADR. See
 * releases/R0197_CPU_Or_Absolute_Short/specs/or_aw_dn_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_L_AW_DN_MATCH ((uint16_t)0x80B8u)

/*
 * OR.L Dn,(xxx).W (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of OR.L (xxx).W,Dn (R0197),
 * mirroring AND's own R0165 establishment pattern.
 *
 * `AM_CPU_OPCODE_OR_L_DN_AW_MASK = 0xF1FF` (identical to R0197's own
 * mask - unchanged). `AM_CPU_OPCODE_OR_L_DN_AW_MATCH = 0x81B8` (from
 * R0197's own `MATCH = 0x80B8` via the established `+0x100`
 * write-opmode step), cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_L_DN_AW_MATCH = 0xC1B8`.
 *
 * Combines R0190's own extension-word-first read-modify-write
 * ordering with R0197's own no-base-register address computation
 * (effective address = sign-extend(16-bit extension word) to 32
 * bits). THREE fallible Memory operations (extension word,
 * destination read, destination write), the read and write sharing
 * one bounds check at the same address (the "shared bounds check"
 * finding, re-confirmed).
 *
 * A7 ALIASING: NOT APPLICABLE, re-confirmed for the WRITE direction
 * too - Absolute Short has no register operand at all, the same
 * construction reason established at R0197.
 *
 * CCR reuses R0178's own write-direction formula unchanged. `pc += 4`.
 * No new ADR.
 * See releases/R0198_CPU_Or_Absolute_Short_Write/specs/or_dn_aw_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_L_DN_AW_MATCH ((uint16_t)0x81B8u)

/*
 * OR.B (xxx).W,Dn / OR.W (xxx).W,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Short's own byte/word
 * wave, READ direction, mirroring AND's own R0166 establishment
 * pattern.
 *
 * From R0197's own `.L` `MATCH = 0x80B8`, byte is opmode `000`
 * (`MATCH = 0x8038`) and word is opmode `001` (`MATCH = 0x8078`) -
 * the established opmode-weight arithmetic, cross-checked against
 * AND's own actual `AM_CPU_OPCODE_AND_B_AW_DN_MATCH = 0xC038` /
 * `AM_CPU_OPCODE_AND_W_AW_DN_MATCH = 0xC078`.
 *
 * Reuses R0197's own no-register, sign-extended-16-bit-extension-word
 * address formula unchanged, combined with R0179's own narrow-read
 * two-sided partial-width OR idiom. TWO fallible Memory operations
 * per size (extension word, effective address). A7 aliasing NOT
 * APPLICABLE at either size - no register operand at all, reused
 * from R0197's own finding. CCR reuses R0019's own byte/word formula
 * unchanged. `pc += 4` at both sizes.
 *
 * **RELEASE GRANULARITY**: READ direction only, mirroring AND's own
 * R0166/OR's own R0183/R0187/R0191/R0195 precedent. No new ADR.
 * See releases/R0199_CPU_Or_Absolute_Short_Byte_Word/specs/or_aw_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_B_AW_DN_MATCH ((uint16_t)0x8038u)
#define AM_CPU_OPCODE_OR_W_AW_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_W_AW_DN_MATCH ((uint16_t)0x8078u)

/*
 * OR.B Dn,(xxx).W / OR.W Dn,(xxx).W (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Short's own byte/word
 * wave, WRITE direction, mirroring AND's own R0167 establishment
 * pattern, closing Absolute Short entirely at every size and
 * direction.
 *
 * From R0199's own byte/word READ-direction `MATCH = 0x8038`/`0x8078`,
 * write is opmode `100`/`101` (`MATCH = 0x8138`/`0x8178`) via the
 * established `+0x100` write-opmode step, cross-checked against AND's
 * own actual `AM_CPU_OPCODE_AND_B_DN_AW_MATCH = 0xC138` /
 * `AM_CPU_OPCODE_AND_W_DN_AW_MATCH = 0xC178`.
 *
 * Combines R0198's own extension-word-first read-modify-write
 * ordering with R0199's own narrow-read Absolute Short address-
 * computation machinery. THREE fallible Memory operations per size
 * (extension word, destination read, destination write), the read
 * and write sharing one bounds check at the same address (the
 * "shared bounds check" finding, re-confirmed). A7 aliasing NOT
 * APPLICABLE at either size - no register operand at all, reused
 * directly from R0198's own finding. CCR reuses R0180's own byte/word
 * write-direction formula unchanged. `pc += 4` at both sizes.
 *
 * **RELEASE GRANULARITY**: WRITE direction, completing Absolute
 * Short's own byte/word wave at every size and direction - the SIXTH
 * of OR's own ten mechanisms to reach that full state - following
 * OR's own established split-by-direction convention. No new ADR.
 * See releases/R0200_CPU_Or_Absolute_Short_Byte_Word_Write/specs/or_aw_dn_semantics_bw_write.md.
 */
#define AM_CPU_OPCODE_OR_B_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_B_DN_AW_MATCH ((uint16_t)0x8138u)
#define AM_CPU_OPCODE_OR_W_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_W_DN_AW_MATCH ((uint16_t)0x8178u)

/*
 * OR.L (xxx).L,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the SEVENTH OR addressing-mode mechanism - Absolute Long,
 * MC68000 mode 111 with register-field sub-selector `001` (fixed,
 * distinct from Absolute Short's own `000`). Establishes the
 * mechanism first at `.L` size, read direction, mirroring AND's own
 * R0168 establishment pattern (itself mirroring MOVE's own R0049/
 * ADD's own R0078).
 *
 * Same MASK shape as R0197 (`0xF1FF`) - only the MATCH's own low 3
 * bits change from `000` to `001`. `AM_CPU_OPCODE_OR_L_AL_DN_MATCH =
 * 0x80B9` (from R0197's own `0x80B8`, flipping bit 0 to select
 * sub-mode `001` instead of `000`), cross-checked against AND's own
 * actual `AM_CPU_OPCODE_AND_L_AL_DN_MATCH = 0xC0B9` and MOVE's own
 * actual `AM_CPU_OPCODE_MOVE_L_AL_DN_MATCH = 0x2039`.
 *
 * *** RE-VERIFIED, NOT ASSUMED: only TWO fallible Memory operations,
 * not three ***. Reused directly from AND's own R0168 finding: the
 * 32-bit absolute address is read with a SINGLE `am_memory_read32`
 * call at `pc+2`, NOT two separate 16-bit reads combined by hand. No
 * sign-extension either - the 32-bit value read directly IS the
 * address, since it is already full-width (unlike Absolute Short's
 * own 16-bit value).
 *
 * PC advancement: pc += 6 (opcode word + FOUR bytes forming the
 * 32-bit absolute address) - a NEW advancement amount for OR, never
 * used before in OR's own history, but already established by MOVE's
 * own R0049/ADD's own R0078/AND's own R0168.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as
 * Absolute Short (R0197-R0200) - no register operand at all.
 *
 * CCR: IDENTICAL formula to R0177's own finding. No new ADR.
 * See releases/R0201_CPU_Or_Absolute_Long/specs/or_al_dn_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_L_AL_DN_MATCH ((uint16_t)0x80B9u)

/*
 * OR.L Dn,(xxx).L (Motorola MC68000 Family Programmer's Reference
 * Manual): the write-direction mirror of OR.L (xxx).L,Dn (R0201),
 * mirroring AND's own R0169 establishment pattern.
 *
 * `AM_CPU_OPCODE_OR_L_DN_AL_MASK = 0xF1FF` (identical to R0201's own
 * mask - unchanged). `AM_CPU_OPCODE_OR_L_DN_AL_MATCH = 0x81B9` (from
 * R0201's own `MATCH = 0x80B9` via the established `+0x100`
 * write-opmode step), cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_L_DN_AL_MATCH = 0xC1B9`.
 *
 * Combines R0198's own extension-word-first read-modify-write
 * ordering with R0201's own no-base-register, single-32-bit-read
 * address computation (no sign-extension). THREE fallible Memory
 * operations (address word, destination read, destination write),
 * the same count R0198's own Absolute-Short-write mechanism used; the
 * read and write share one bounds check at the same address (the
 * "shared bounds check" finding, re-confirmed).
 *
 * A7 ALIASING: NOT APPLICABLE, re-confirmed for the WRITE direction
 * too - Absolute Long has no register operand at all, the same
 * construction reason established at R0201.
 *
 * CCR reuses OR.L Dn,(An)'s own R0178 write-direction formula
 * unchanged. `pc += 6`. No new ADR.
 * See releases/R0202_CPU_Or_Absolute_Long_Write/specs/or_dn_al_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_L_DN_AL_MATCH ((uint16_t)0x81B9u)

/*
 * OR.B (xxx).L,Dn / OR.W (xxx).L,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Long's own byte/word wave,
 * READ direction, mirroring AND's own R0170 establishment pattern.
 *
 * From R0201's own `.L` `MATCH = 0x80B9`, byte is opmode `000`
 * (`MATCH = 0x8039`) and word is opmode `001` (`MATCH = 0x8079`) -
 * the established opmode-weight arithmetic, cross-checked against
 * AND's own actual `AM_CPU_OPCODE_AND_B_AL_DN_MATCH = 0xC039` /
 * `AM_CPU_OPCODE_AND_W_AL_DN_MATCH = 0xC079`.
 *
 * Reuses R0201's own no-register, single-32-bit-read address formula
 * unchanged (no sign-extension), combined with R0179's own narrow-
 * read two-sided partial-width OR idiom. TWO fallible Memory
 * operations per size (address word, effective address). A7 aliasing
 * NOT APPLICABLE at either size - no register operand at all, reused
 * from R0201's own finding. CCR reuses R0019's own byte/word formula
 * unchanged. `pc += 6` at both sizes.
 *
 * **RELEASE GRANULARITY**: READ direction only, mirroring AND's own
 * R0170/OR's own R0183/R0187/R0191/R0195/R0199 precedent. No new ADR.
 * See releases/R0203_CPU_Or_Absolute_Long_Byte_Word/specs/or_al_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_B_AL_DN_MATCH ((uint16_t)0x8039u)
#define AM_CPU_OPCODE_OR_W_AL_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_W_AL_DN_MATCH ((uint16_t)0x8079u)

/*
 * OR.B Dn,(xxx).L / OR.W Dn,(xxx).L (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Long's own byte/word wave,
 * WRITE direction, mirroring AND's own R0171 establishment pattern.
 *
 * From R0203's own READ-direction `MATCH`s (`0x8039`/`0x8079`), the
 * established `+0x100` write-opmode step gives `MATCH = 0x8139`
 * (byte) and `MATCH = 0x8179` (word), cross-checked against AND's own
 * actual `AM_CPU_OPCODE_AND_B_DN_AL_MATCH = 0xC139` /
 * `AM_CPU_OPCODE_AND_W_DN_AL_MATCH = 0xC179`.
 *
 * Combines R0202's own extension-word-first read-modify-write
 * ordering with R0203's own no-register, single-32-bit-read,
 * no-sign-extension address computation, confirmed by direct
 * inspection of AND's own `handle_and_b_dn_al`/`handle_and_w_dn_al`.
 * THREE fallible Memory operations per size (address word, destination
 * read, destination write) - re-verified fresh, not assumed from the
 * READ direction's own TWO-operation count. A7 aliasing NOT APPLICABLE
 * at either size - no register operand at all. CCR reuses R0180's own
 * byte/word write-direction formula unchanged. `pc += 6` at both
 * sizes.
 *
 * **RELEASE GRANULARITY**: WRITE direction only, both sizes bundled
 * into one Release, mirroring AND's own R0171/OR's own R0184/R0188/
 * R0192/R0196/R0200 precedent. This Release closes Absolute Long
 * entirely - the SEVENTH of OR's own ten mechanisms to reach 100%
 * completion at every size and direction. No new ADR.
 * See releases/R0204_CPU_Or_Absolute_Long_Byte_Word_Write/specs/or_dn_al_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_B_DN_AL_MATCH ((uint16_t)0x8139u)
#define AM_CPU_OPCODE_OR_W_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_W_DN_AL_MATCH ((uint16_t)0x8179u)

/*
 * OR.L (d16,PC),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): OR's own EIGHTH addressing-mode mechanism, PC-relative
 * Displacement, mirroring MOVE's own R0053/ADD's own R0081/AND's own
 * R0172 establishment pattern.
 *
 * Same `0xF1FF` MASK shape as R0197-R0204; `MATCH = 0x80BA` (from
 * R0201's own `0x80B9`, continuing the sub-mode-increments-by-1
 * arithmetic already confirmed at the MOVE, ADD, AND, and OR mnemonic
 * boundaries), cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_L_PCDI_DN_MATCH = 0xC0BA`.
 *
 * Base = `cpu->pc + 2` (the address of the extension word itself),
 * reused directly from MOVE's own R0053/ADD's own R0081/AND's own
 * R0172 finding - no `read_address_register` call at all, a genuinely
 * new register role for OR.
 *
 * *** RE-VERIFIED FRESH, NOT ASSUMED: THIS MECHANISM HAS NO WRITE
 * DIRECTION, BY REAL HARDWARE CONSTRUCTION *** - confirmed via direct
 * inspection of AND's own R0172 finding and its own citation of
 * Musashi's own opcode table (no `or ... pcdi d`-shaped destination
 * row exists anywhere; PC-relative is not an "alterable" addressing
 * mode for any instruction). This is the FIRST OR mechanism to
 * permanently break the read-then-write-mirror pattern established
 * across R0177-R0204.
 *
 * TWO fallible Memory operations (extension word, effective address).
 * CCR reuses R0177's own OR.L (An),Dn formula unchanged. A7 aliasing
 * NOT APPLICABLE, for a THIRD distinct reason within OR's own history
 * (no An/Dn register operand of any kind - the base is the program
 * counter itself). `pc += 4`. No new ADR.
 * See releases/R0205_CPU_Or_Pc_Relative_Displacement/specs/or_pcdi_dn_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_L_PCDI_DN_MATCH ((uint16_t)0x80BAu)

/*
 * OR.B (d16,PC),Dn / OR.W (d16,PC),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): PC-relative Displacement's own
 * byte/word wave, its own only direction, mirroring ADD's own R0082/
 * SUB's own R0118/CMP's own R0139 establishment pattern at the
 * identical mechanism. Deliberately NOT mirroring AND's own R0172
 * transition - AND never implemented this byte/word wave at all (a
 * genuine gap discovered during this Release's own Gate 0, tracked in
 * CPU_MILESTONE_STATE.md's own Known Architectural Gaps Registry).
 *
 * From R0205's own `.L` `MATCH = 0x80BA`, byte is opmode `000`
 * (`MATCH = 0x803A`) and word is opmode `001` (`MATCH = 0x807A`) - the
 * established opmode-weight arithmetic, cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_B_PCDI_DN_MATCH = 0xD03A` /
 * `AM_CPU_OPCODE_ADD_W_PCDI_DN_MATCH = 0xD07A` and SUB's own actual
 * `AM_CPU_OPCODE_SUB_B_PCDI_DN_MATCH = 0x903A` /
 * `AM_CPU_OPCODE_SUB_W_PCDI_DN_MATCH = 0x907A`. `MASK = 0xF1FF` for
 * both (identical to R0205's own mask, unchanged).
 *
 * Base = `cpu->pc + 2` unchanged from R0205's own finding, combined
 * with R0179's own narrow-read two-sided partial-width OR idiom. TWO
 * fallible Memory operations per size (extension word, effective
 * address). NO WRITE DIRECTION at either size, re-confirmed unchanged
 * from R0205's own finding - the hardware restriction is
 * size-independent. A7 aliasing NOT APPLICABLE at either size, reused
 * from R0205's own finding. CCR reuses R0019's own byte/word formula
 * unchanged. `pc += 4` at both sizes.
 *
 * **RELEASE GRANULARITY**: byte and word bundled into ONE Release (no
 * write direction to split against), mirroring ADD's own R0082/SUB's
 * own R0118/CMP's own R0139/OR's own R0183/R0187/R0191/R0195/R0199
 * precedent. This Release closes PC-relative Displacement entirely -
 * the EIGHTH of OR's own ten mechanisms to reach 100% completion at
 * every size, its own only direction. No new ADR.
 * See releases/R0206_CPU_Or_Pc_Relative_Displacement_Byte_Word/specs/or_pcdi_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_B_PCDI_DN_MATCH ((uint16_t)0x803Au)
#define AM_CPU_OPCODE_OR_W_PCDI_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_W_PCDI_DN_MATCH ((uint16_t)0x807Au)

/*
 * OR.L (d8,PC,Xn),Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): OR's own NINTH addressing-mode mechanism, PC-relative
 * Indexed, mirroring MOVE's own R0055/ADD's own R0083/AND's own R0173
 * establishment pattern.
 *
 * Same `0xF1FF` MASK shape as R0205-R0206; `MATCH = 0x80BB` (from
 * R0205's own `0x80BA`, continuing the sub-mode-increments-by-1
 * arithmetic already confirmed at the MOVE, ADD, AND, and OR mnemonic
 * boundaries), cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_L_PCIX_DN_MATCH = 0xC0BB`.
 *
 * Combines R0193's own Indexed index-decode machinery (brief extension
 * word: index type/register/W-L-size bit, 8-bit displacement)
 * unchanged with R0205's own program-counter-as-base machinery
 * (`cpu->pc + 2` substituted for `read_address_register(cpu, reg_an)`
 * as the base term only) - the FIRST OR mechanism to combine "no
 * register base" with "a real register index" in one handler.
 *
 * *** RE-VERIFIED FRESH, INDEPENDENTLY OF R0205's OWN FINDING (not
 * assumed transitively): THIS MECHANISM ALSO HAS NO WRITE DIRECTION,
 * BY REAL HARDWARE CONSTRUCTION *** - confirmed via direct inspection
 * of AND's own R0173 finding and Musashi's own opcode table (no
 * `or ... pcix x`-shaped destination row exists anywhere).
 *
 * TWO fallible Memory operations (extension word, effective address).
 * CCR reuses R0177's own OR.L (An),Dn formula unchanged. A7 aliasing
 * NOT APPLICABLE to the base (no base register at all, same reason as
 * R0205) but APPLICABLE to the index role (reused from R0193's own
 * Indexed finding, confirmed in both user mode/usp and supervisor
 * mode/ssp). `pc += 4`. No new ADR.
 * See releases/R0207_CPU_Or_Pc_Relative_Indexed/specs/or_pcix_dn_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_L_PCIX_DN_MATCH ((uint16_t)0x80BBu)

/*
 * OR.B (d8,PC,Xn),Dn / OR.W (d8,PC,Xn),Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): PC-relative Indexed's own byte/word
 * wave, its own only direction, mirroring ADD's own R0084/AND's own
 * R0174 establishment pattern at the identical mechanism.
 *
 * From R0207's own `.L` `MATCH = 0x80BB`, byte is opmode `000`
 * (`MATCH = 0x803B`) and word is opmode `001` (`MATCH = 0x807B`) - the
 * established opmode-weight arithmetic, cross-checked against ADD's
 * own actual `AM_CPU_OPCODE_ADD_B_PCIX_DN_MATCH = 0xD03B` /
 * `AM_CPU_OPCODE_ADD_W_PCIX_DN_MATCH = 0xD07B` and AND's own actual
 * `AM_CPU_OPCODE_AND_B_PCIX_DN_MATCH = 0xC03B` /
 * `AM_CPU_OPCODE_AND_W_PCIX_DN_MATCH = 0xC07B`. `MASK = 0xF1FF` for
 * both (identical to R0207's own mask, unchanged).
 *
 * Base/index formulas unchanged from R0207's own `.L` finding,
 * narrowed to byte/word width, combined with R0179's own narrow-read
 * two-sided partial-width OR idiom. TWO fallible Memory operations per
 * size (extension word, effective address). NO WRITE DIRECTION at
 * either size, re-confirmed unchanged from R0207's own finding. A7
 * aliasing NOT APPLICABLE to the base at either size (same reason as
 * R0207); APPLICABLE to the index role at either size, reused from
 * R0193's/R0207's own finding. CCR reuses R0019's own byte/word
 * formula unchanged. `pc += 4` at both sizes.
 *
 * **RELEASE GRANULARITY**: byte and word bundled into ONE Release (no
 * write direction to split against), mirroring ADD's own R0084/AND's
 * own R0174/OR's own R0183/R0187/R0191/R0195/R0199/R0206 precedent.
 * This Release closes PC-relative Indexed entirely - the NINTH of
 * OR's own ten mechanisms to reach 100% completion at every size, its
 * own only direction. No new ADR.
 * See releases/R0208_CPU_Or_Pc_Relative_Indexed_Byte_Word/specs/or_pcix_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_B_PCIX_DN_MATCH ((uint16_t)0x803Bu)
#define AM_CPU_OPCODE_OR_W_PCIX_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_W_PCIX_DN_MATCH ((uint16_t)0x807Bu)

/*
 * OR.L #imm,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the TENTH AND FINAL OR addressing-mode mechanism -
 * Immediate, mirroring MOVE's own R0057/ADD's own R0085/AND's own
 * R0175 establishment pattern.
 *
 * Same `0xF1FF` MASK shape as R0207-R0208; `MATCH = 0x80BC` (from
 * R0207's own `0x80BB`, continuing the sub-mode-increments-by-1
 * arithmetic already confirmed at the MOVE, ADD, AND, and OR mnemonic
 * boundaries), cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_L_IMM_DN_MATCH = 0xC0BC` and ADD's own actual
 * `AM_CPU_OPCODE_ADD_L_IMM_DN_MATCH = 0xD0BC`.
 *
 * *** THE KEY FACT, reused directly from MOVE's own R0057/ADD's own
 * R0085/AND's own R0175 finding: immediate operands are NOT fetched
 * via any effective-address computation at all - the extension
 * word(s) themselves ARE the operand's own value. *** The FIRST OR
 * addressing-mode handler with only ONE fallible Memory operation
 * total (a single `am_memory_read32` at `cpu->pc + 2`, no
 * `read_address_register` call at all).
 *
 * *** RE-VERIFIED FRESH, NOT ASSUMED: THIS MECHANISM HAS NO WRITE
 * DIRECTION, FOR A GENUINELY DIFFERENT REASON THAN EITHER PC-RELATIVE
 * MECHANISM (R0205/R0207) *** - confirmed via direct inspection of
 * AND's own R0175 finding and Musashi's own opcode table: an
 * immediate value has no address at all to write back to, not even
 * semantically well-formed as a destination (unlike the PC-relative
 * family's own hardware-forbidden-but-addressable case).
 *
 * CCR reuses R0177's own OR.L (An),Dn formula. `pc += 6`. A7 aliasing
 * NOT APPLICABLE - no register operand of ANY role whatsoever, not
 * even an index. No new ADR.
 * See releases/R0209_CPU_Or_Immediate/specs/or_imm_dn_semantics.md.
 */
#define AM_CPU_OPCODE_OR_L_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_L_IMM_DN_MATCH ((uint16_t)0x80BCu)

/*
 * OR.B #imm,Dn / OR.W #imm,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): Immediate's own byte/word second wave for the
 * (only) read direction, mirroring ADD's own R0086/AND's own R0176
 * establishment pattern at the identical mechanism. Closes OR's own
 * ENTIRE addressing-mode surface.
 *
 * From R0209's own `.L` `MATCH = 0x80BC`, byte is opmode `000`
 * (`MATCH = 0x803C`) and word is opmode `001` (`MATCH = 0x807C`) -
 * the established opmode-weight arithmetic, cross-checked against
 * AND's own actual `AM_CPU_OPCODE_AND_B_IMM_DN_MATCH = 0xC03C` /
 * `AM_CPU_OPCODE_AND_W_IMM_DN_MATCH = 0xC07C` and ADD's own actual
 * `AM_CPU_OPCODE_ADD_B_IMM_DN_MATCH = 0xD03C` /
 * `AM_CPU_OPCODE_ADD_W_IMM_DN_MATCH = 0xD07C`. `MASK = 0xF1FF` for
 * both (identical to R0209's own mask, unchanged).
 *
 * *** THE KEY FACT, re-verified fresh against AND's own R0176/ADD's
 * own R0086/MOVE's own R0058 finding: a byte-sized immediate is read
 * as a FULL 16-bit extension word via `am_memory_read16`, then masked
 * to its own low 8 bits - NOT a direct `am_memory_read8` call, a
 * genuine departure from every other byte-sized OR handler in this
 * project. *** The WORD form reads the full 16-bit value directly.
 * `pc += 4` for BOTH sizes (genuinely different from R0209's own
 * `.L`-size `pc += 6`). ONE fallible Memory operation only, at each
 * size - no "effective address read failure" category at either
 * size, reused unchanged from R0209's own finding. CCR reuses R0019's
 * own byte/word formula. A7 aliasing NOT APPLICABLE at either size.
 *
 * **RELEASE GRANULARITY**: byte and word bundled into ONE Release (no
 * write direction to split against), mirroring ADD's own R0086/AND's
 * own R0176/OR's own R0183/R0187/R0191/R0195/R0199/R0206/R0208
 * precedent. No new ADR.
 * See releases/R0210_CPU_Or_Immediate_Byte_Word/specs/or_imm_dn_semantics_bw.md.
 */
#define AM_CPU_OPCODE_OR_B_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_B_IMM_DN_MATCH ((uint16_t)0x803Cu)
#define AM_CPU_OPCODE_OR_W_IMM_DN_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_OR_W_IMM_DN_MATCH ((uint16_t)0x807Cu)

/*
 * EOR.L Dn,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): the mnemonic R0016 deliberately deferred, evaluated and
 * implemented now that it can be isolated on its own.
 *
 *   EOR.L Dn,Dn: 1011 DDD 110 000 SSS   (top nibble 1011, same as CMP)
 *
 * *** REGISTER ROLES ARE REVERSED FROM EVERY OTHER TWO-OPERAND
 * INSTRUCTION IN THIS PROJECT. *** EOR has no forward form at all -
 * "EOR Dn,<ea>" is its only assembler syntax, confirmed directly:
 * "Source XOR Destination -> Destination," with Dn named the source.
 * DDD (bits 11-9) is therefore the SOURCE, and SSS (bits 2-0, <ea>
 * fixed to Dn-direct mode 000 for this Release's scope) is the
 * DESTINATION that receives the write. MOVE/ADD/SUB/CMP/AND/OR all
 * have bits 11-9 as the destination - do not copy that role
 * assignment here.
 *
 * Verified: EOR Dn,<ea> with Dn=D0 (source), <ea>=D1 (destination) =
 * 0xB181 (0xB181 & 0xF1F8 == 0xB180).
 *
 * No adjacency hazard: CMPA.L lives at opmode 111 (0xB1C0), a
 * different opmode value entirely. CMPM.L lives within this same
 * opmode (110) but requires <ea> mode = 001 (a fixed marker pattern,
 * e.g. 0xB188) - this match's fixed mode 000 excludes it, the same
 * structural argument R0012 already established for CMP.L, reused
 * directly rather than re-derived.
 *
 * CCR: identical shape to AND.L/OR.L (R0016) - X not affected, N/Z
 * data-dependent, V/C unconditionally cleared.
 *
 * EOR.L Dn,Dn with the Dn field and <ea> field selecting the SAME
 * register (e.g. "EOR D3,D3") computes D3 XOR D3, always exactly
 * zero for any value - the same surface fact as SUB.L D3,D3's own
 * always-zero case (R0011), but for a genuinely different reason
 * (XOR-with-self is definitionally zero; subtraction-from-self is
 * arithmetically zero).
 *
 * This Release covers EOR.L only. tests/machine/test_cpu_cmp.c is
 * NOT touched: its opcode 0xB100 regression corresponds to opmode
 * 100 (byte) - EOR.B's own future territory, not EOR.L's (opmode
 * 110) - that correction remains deferred to whichever future
 * Release implements EOR.B specifically. See
 * releases/R0017_CPU_Logical_Eor_Long/specs/logical_eor_semantics.md.
 */
#define AM_CPU_OPCODE_EOR_L_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_L_DN_DN_MATCH ((uint16_t)0xB180u)

/*
 * EOR.B Dn,Dn, EOR.W Dn,Dn (Motorola MC68000 Family Programmer's
 * Reference Manual): the deferred "second wave" R0017 itself named -
 * same EOR encoding family as EOR.L above, only the opmode field
 * (bits 8-6) differs: 100=byte, 101=word (110=long, already used by
 * EOR_L). Same reversed-role assignment as EOR.L: DDD (bits 11-9,
 * Dn) is the SOURCE, SSS (bits 2-0, <ea>, fixed to Dn-direct mode
 * 000) is the DESTINATION that receives the write.
 *
 *   EOR.B Dn,Dn: 1011 DDD 100 000 SSS
 *   EOR.W Dn,Dn: 1011 DDD 101 000 SSS
 *
 * Verified: EOR Dn,<ea> with Dn=D0 (source), <ea>=D1 (destination) at
 * byte size = 0xB101 (0xB101 & 0xF1F8 == 0xB100); at word size =
 * 0xB141 (0xB141 & 0xF1F8 == 0xB140).
 *
 * No adjacency hazard from CMPA (no byte form exists; its word form
 * lives at opmode 011, not 100/101). CMPM.B/CMPM.W live within EOR's
 * own opmode range here but require the same fixed <ea>-mode marker
 * (= 001) CMPM.L already used (R0017) - this match's fixed mode 000
 * excludes them, the same structural argument reused a third time.
 *
 * IMPORTANT: 0xB100 (dst=src=D0 in CMP's own naming) is the EXACT
 * opcode tests/machine/test_cpu_cmp.c's own regression test
 * (test_cmp_does_not_misdecode_opmode_100_shaped_opcode) used to
 * assert AM_ERROR_OPCODE_NOT_IMPLEMENTED, predicted by R0016/R0017 to
 * need correction once EOR.B became real. This Release makes that
 * correction: EOR D0,D0 at byte width is always exactly zero (the
 * same self-XOR fact EOR.L D3,D3 established, R0017) - the FIRST
 * "own-regression-opcode-now-real" correction in this project that
 * crosses mnemonics (test_cpu_cmp.c belongs to CMP, not EOR; the two
 * only collide because they share top nibble 1011). See
 * releases/R0018_CPU_Logical_Eor_Byte_Word/specs/logical_eor_semantics_bw.md.
 */
#define AM_CPU_OPCODE_EOR_B_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_B_DN_DN_MATCH ((uint16_t)0xB100u)
#define AM_CPU_OPCODE_EOR_W_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_W_DN_DN_MATCH ((uint16_t)0xB140u)

/*
 * EOR.L Dn,(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): EOR's own FIRST addressing-mode mechanism, Address
 * Register Indirect, opening EOR's own `<ea>` phase - the final
 * mnemonic in the CMP/AND/OR/EOR family. Mirrors AND's own R0144/
 * OR's own R0177/ADD's own R0059/SUB's own R0087/CMP's own R0124
 * establishment pattern for this same mechanism, but with EOR's own
 * role-reversal quirk already established at R0017/R0018 (Dn is the
 * SOURCE, `<ea>` is the DESTINATION) now extended beyond Dn,Dn for
 * the first time.
 *
 * *** GENUINELY DIFFERENT STRUCTURAL SHAPE FROM EVERY OTHER MNEMONIC
 * IN THIS PROJECT, RE-CONFIRMED VIA DIRECT INSPECTION OF THE CACHED
 * MUSASHI SOURCE (m68k_in.c) BEFORE WRITING ANY CODE: *** unlike
 * AND/OR/ADD/SUB/CMP, which each use a DIFFERENT opmode value for
 * `Dn,Dn` (000/001/010) versus their own `<ea>`-read direction (same
 * opmode, ea-mode field wildcarded) versus their own `<ea>`-write
 * direction (opmode +0x80/+0x100), EOR uses THE SAME OPMODE VALUE
 * (100/101/110, matching R0017's/R0018's own Dn,Dn opmode) for BOTH
 * `Dn,Dn` (mode field fixed at `000`) AND every `<ea>` form (mode
 * field covering `010`-`111`) - the two forms are distinguished
 * PURELY BY THE MODE FIELD, not by a different opmode. Confirmed
 * directly from Musashi's own opcode table: `eor 32 . .` (the `<ea>`
 * form) shares the identical `1011...110......` bit pattern with `eor
 * 32 . d` (`Dn,Dn`) at the opmode position, differing only in the
 * mode/register bits.
 *
 * *** THERE IS ONLY ONE DIRECTION, NOT TWO: THE `<ea>` FORM IS ALWAYS
 * READ-MODIFY-WRITE AT `<ea>`, WITH NO SEPARATE "READ `<ea>` INTO Dn"
 * DIRECTION AT ALL. *** Confirmed directly from Musashi's own
 * `eor_32_._.` handler: `ea = GET_EA_AY_32; res = DX ^
 * m68ki_read_32(ea); m68ki_write_32(ea, res);` - this is a structural
 * mirror image of AND's/OR's own WRITE direction (`<ea> = <ea> & Dn`
 * / `<ea> = <ea> | Dn`), not an independent new shape. EOR therefore
 * needs only ONE Release per mechanism where AND/OR each needed two
 * (a read-direction and a write-direction) - a structurally smaller
 * surface than AND's/OR's own, for the opposite underlying reason
 * CMP's surface was smaller (CMP never writes; EOR's `<ea>` form
 * always writes).
 *
 * `MATCH = 0xB190` (from EOR.L Dn,Dn's own `0xB180`, the established
 * `+0x10` ea-mode step, re-derived fresh from EOR's own actual base
 * value - not assumed to transfer merely because every other mnemonic
 * in this family followed the identical step at this identical
 * mechanism). `MASK = 0xF1F8` (identical shape - wildcards the DDD
 * source-register field, bits 11-9, and the ea's own register field,
 * bits 2-0, keeping the ea-mode field, bits 5-3, fixed at `010`).
 *
 * TWO fallible Memory operations (destination read, destination
 * write; no extension word - Address Register Indirect never has
 * one). `read_address_register` reused unchanged for the `<ea>`'s own
 * base. CCR reuses R0017's own Dn,Dn formula unchanged (N/Z
 * data-dependent, V/C unconditionally cleared, X never touched). A7
 * aliasing NOT APPLICABLE at Address Register Indirect (no
 * auto-modify), but APPLICABLE at the destination role itself
 * (reused from AND's/OR's own equivalent finding), confirmed in both
 * privilege modes. `pc += 2`. The "shared bounds check" finding
 * (read and write at the identical address share one bounds check in
 * this project's own flat Memory model) expected to re-confirm
 * unchanged.
 *
 * No adjacency hazard: same reasoning as R0017's own Dn,Dn
 * finding - CMPA.L lives at opmode 111, a different opmode value
 * entirely. CMPM.L lives within this same opmode (110) but requires
 * ea-mode = `001` (An direct, a fixed marker pattern reserved by
 * CMPM specifically) - this Release's own fixed ea-mode `010`
 * excludes it structurally, since mode `001` is not even a member of
 * the legal `<ea>` set for data-manipulation instructions (Musashi's
 * own legend confirms the allowed set begins at `A` = mode `010`,
 * omitting mode `001` entirely).
 *
 * No new ADR. See
 * releases/R0211_CPU_Eor_Address_Register_Indirect/specs/eor_dn_ai_semantics.md.
 */
#define AM_CPU_OPCODE_EOR_L_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_L_DN_AI_MATCH ((uint16_t)0xB190u)

/*
 * EOR.B Dn,(An) / EOR.W Dn,(An) (Motorola MC68000 Family Programmer's
 * Reference Manual): Address Register Indirect's own byte/word wave,
 * its own only direction, mirroring AND's own R0146-R0147/OR's own
 * R0179-R0180 establishment pattern at the identical mechanism,
 * narrowed to EOR's own always-read-modify-write shape (R0211).
 * Closes EOR's own Address Register Indirect mechanism ENTIRELY - a
 * single mechanism closed in just TWO Releases (R0211-R0212) where
 * AND/OR each needed FOUR, since EOR has no separate read-direction
 * wave to also implement.
 *
 * From EOR.B/W Dn,Dn's own R0018 `MATCH = 0xB100`/`0xB140`, the same
 * `+0x10` ea-mode step R0211 used at `.L` gives `MATCH = 0xB110`
 * (byte) and `MATCH = 0xB150` (word) - re-derived fresh, not assumed
 * merely because R0211's own step transfers mechanically. `MASK =
 * 0xF1F8` for both (identical to R0211's own mask, unchanged).
 *
 * Combines R0211's own read-modify-write-at-`<ea>` shape with AND's/
 * OR's own narrow-width write-direction idiom (destination's stale
 * upper bits preserved, source narrowed to its own low byte/word
 * before the XOR), reused from AND's own R0147/OR's own R0180
 * finding, applied to EOR's own reversed roles. TWO fallible Memory
 * operations per size (destination read, destination write),
 * identical to R0211's own `.L` finding. CCR reuses R0018's own
 * EOR.B/W Dn,Dn formula. A7 aliasing NOT APPLICABLE to the auto-modify
 * side effect at either size (same reason as R0211); APPLICABLE to
 * the destination role at either size, confirmed in both privilege
 * modes. `pc += 2` at both sizes (no extension word at this
 * mechanism).
 *
 * **RELEASE GRANULARITY**: byte and word bundled into ONE Release, no
 * sibling direction exists to split against at ANY of EOR's own
 * mechanisms. No new ADR.
 * See releases/R0212_CPU_Eor_Address_Register_Indirect_Byte_Word/specs/eor_dn_ai_semantics_bw.md.
 */
#define AM_CPU_OPCODE_EOR_B_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_B_DN_AI_MATCH ((uint16_t)0xB110u)
#define AM_CPU_OPCODE_EOR_W_DN_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_W_DN_AI_MATCH ((uint16_t)0xB150u)

/*
 * EOR.L Dn,(An)+ (Motorola MC68000 Family Programmer's Reference
 * Manual): EOR's own SECOND addressing-mode mechanism, Postincrement,
 * its own only direction, mirroring AND's own R0149/OR's own R0182
 * write-direction establishment pattern at the identical mechanism
 * (EOR has no separate read-direction Postincrement Release, per its
 * own established single-direction shape - R0211's own Gate 0
 * finding).
 *
 * From EOR.L Dn,(An)'s own R0211 `MATCH = 0xB190`, Postincrement is
 * ea-mode `011` (`+0x08` step from Address Register Indirect's own
 * `010`) - the identical step AND's own R0145->R0149 (`0xC190` ->
 * `0xC198`) and OR's own R0178->R0182 (`0x8190` -> `0x8198`) each used
 * at their own write-direction Postincrement Release, re-derived fresh
 * from EOR's own actual `0xB190` base value. `MATCH = 0xB198`. `MASK =
 * 0xF1F8`, unchanged.
 *
 * READ-MODIFY-WRITE THEN INCREMENT, confirmed by direct inspection of
 * AND's own `handle_and_l_dn_pi`: read the old value at the
 * PRE-increment address, compute the EOR result, write it back to
 * that SAME pre-increment address, THEN increment the address
 * register by 4 - only after a successful write. If the read or the
 * write fails, the address register remains completely untouched.
 * TWO fallible Memory operations (destination read, destination
 * write). A7 exception NOT APPLICABLE at `.L` size (the `+2`/`-2` A7
 * stack-alignment exception only matters for byte-size Postincrement/
 * Predecrement, reused from AND's/OR's own equivalent finding). CCR
 * reuses EOR.L Dn,(An)'s own R0211 formula unchanged. `pc += 2`. No
 * new ADR.
 * See releases/R0213_CPU_Eor_Postincrement/specs/eor_dn_pi_semantics.md.
 */
#define AM_CPU_OPCODE_EOR_L_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_L_DN_PI_MATCH ((uint16_t)0xB198u)

/*
 * EOR.B Dn,(An)+ / EOR.W Dn,(An)+ (Motorola MC68000 Family
 * Programmer's Reference Manual): Postincrement's own byte/word wave,
 * its own only direction, mirroring AND's own R0150-R0151/OR's own
 * R0183-R0184 establishment pattern at the identical mechanism,
 * narrowed to EOR's own always-read-modify-write shape (R0213).
 * Closes EOR's own Postincrement mechanism ENTIRELY - a single
 * mechanism closed in just TWO Releases (R0213-R0214) where AND/OR
 * each needed FOUR, since EOR has no separate read-direction wave to
 * also implement.
 *
 * From EOR.B/W Dn,(An)'s own R0212 `MATCH = 0xB110`/`0xB150`, the same
 * `+0x08` ea-mode step R0213 used at `.L` gives `MATCH = 0xB118`
 * (byte) and `MATCH = 0xB158` (word) - re-derived fresh, not assumed
 * merely because R0213's own step transfers mechanically. `MASK =
 * 0xF1F8` for both (identical to R0213's own mask, unchanged).
 *
 * Combines R0213's own read-modify-write-then-increment shape with
 * AND's/OR's own narrow-width write-direction idiom (destination's
 * stale upper bits preserved, source narrowed to its own low
 * byte/word before the XOR), reused from AND's own R0151/OR's own
 * R0184 finding, applied to EOR's own reversed roles. TWO fallible
 * Memory operations per size (destination read, destination write).
 * CCR reuses R0018's own EOR.B/W Dn,Dn formula.
 *
 * **A7 STACK-ALIGNMENT EXCEPTION, OBSERVABLE FOR THE FIRST TIME IN
 * EOR'S OWN HISTORY**: reuses `postincrement_byte_amount` unchanged
 * (returns 2 when the target register is A7, 1 otherwise) at BYTE
 * size only - `.W`'s own natural increment of 2 is already even, so
 * no correction is needed there, identical to every other mnemonic's
 * own established finding.
 *
 * `pc += 2` at both sizes (no extension word at this mechanism). No
 * new ADR.
 * See releases/R0214_CPU_Eor_Postincrement_Byte_Word/specs/eor_dn_pi_semantics_bw.md.
 */
#define AM_CPU_OPCODE_EOR_B_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_B_DN_PI_MATCH ((uint16_t)0xB118u)
#define AM_CPU_OPCODE_EOR_W_DN_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_W_DN_PI_MATCH ((uint16_t)0xB158u)

/*
 * EOR.L Dn,(An)- (Motorola MC68000 Family Programmer's Reference
 * Manual): EOR's own THIRD addressing-mode mechanism, Predecrement,
 * its own only direction, mirroring AND's own R0152/OR's own R0186
 * write-direction establishment pattern at the identical mechanism
 * (EOR has no separate read-direction Predecrement Release, per its
 * own established single-direction shape).
 *
 * From EOR.L Dn,(An)'s own R0211 `MATCH = 0xB190`, Predecrement is
 * ea-mode `100` (`+0x10` step from Address Register Indirect's own
 * `010`) - the identical step AND's own R0145->R0149 (`0xC190` ->
 * `0xC1A0`) and OR's own R0178->R0186 (`0x8190` -> `0x81A0`) each used
 * at their own write-direction Predecrement Release, re-derived fresh
 * from EOR's own actual `0xB190` base value. `MATCH = 0xB1A0`. `MASK =
 * 0xF1F8`, unchanged.
 *
 * DECREMENT-THEN-READ-MODIFY-WRITE, confirmed by direct inspection of
 * AND's own `handle_and_l_dn_pd`: compute `new_address = An - 4`
 * FIRST, read the old value at `new_address`, compute the EOR result,
 * write it back to that SAME `new_address`, THEN commit `An =
 * new_address` - only after a successful write. If the read or the
 * write fails, the address register remains completely untouched.
 * TWO fallible Memory operations (destination read, destination
 * write). A7 exception NOT APPLICABLE at `.L` size (the `-2` A7
 * stack-alignment exception only matters for byte-size Postincrement/
 * Predecrement, reused from AND's/OR's own equivalent finding). CCR
 * reuses EOR.L Dn,(An)'s own R0211 formula unchanged. `pc += 2`. No
 * new ADR.
 * See releases/R0215_CPU_Eor_Predecrement/specs/eor_dn_pd_semantics.md.
 */
#define AM_CPU_OPCODE_EOR_L_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_L_DN_PD_MATCH ((uint16_t)0xB1A0u)

/*
 * EOR.B Dn,-(An) / EOR.W Dn,-(An) (Motorola MC68000 Family
 * Programmer's Reference Manual): Predecrement's own byte/word wave,
 * its own only direction, mirroring AND's own R0153/OR's own R0187
 * write-direction establishment pattern at the identical mechanism,
 * narrowed to EOR's own always-read-modify-write shape (R0215).
 * Closes EOR's own Predecrement mechanism ENTIRELY - a single
 * mechanism closed in just TWO Releases (R0215-R0216) where AND/OR
 * each needed FOUR, since EOR has no separate read-direction wave to
 * also implement.
 *
 * From EOR.B/W Dn,(An)'s own R0212 `MATCH = 0xB110`/`0xB150`, the same
 * `+0x10` ea-mode step R0215 used at `.L` gives `MATCH = 0xB120`
 * (byte) and `MATCH = 0xB160` (word) - re-derived fresh, not assumed
 * merely because R0215's own step transfers mechanically. `MASK =
 * 0xF1F8` for both (identical to R0215's own mask, unchanged).
 *
 * Combines R0215's own decrement-then-read-modify-write shape with
 * AND's/OR's own narrow-width write-direction idiom (destination's
 * stale upper bits preserved, source narrowed to its own low
 * byte/word before the XOR), reused from AND's own R0153/OR's own
 * R0187 finding, applied to EOR's own reversed roles. TWO fallible
 * Memory operations per size (destination read, destination write).
 * CCR reuses R0018's own EOR.B/W Dn,Dn formula.
 *
 * **A7 STACK-ALIGNMENT EXCEPTION, OBSERVABLE FOR THE FIRST TIME IN
 * EOR'S OWN PREDECREMENT HISTORY**: reuses `predecrement_byte_amount`
 * unchanged (returns 2 when the target register is A7, 1 otherwise,
 * per R0033's own established naming discipline of a SEPARATE
 * function from `postincrement_byte_amount` even though both compute
 * an identical magnitude) at BYTE size only - `.W`'s own natural
 * decrement of 2 is already even, so no correction is needed there.
 *
 * `pc += 2` at both sizes (no extension word at this mechanism). No
 * new ADR.
 * See releases/R0216_CPU_Eor_Predecrement_Byte_Word/specs/eor_dn_pd_semantics_bw.md.
 */
#define AM_CPU_OPCODE_EOR_B_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_B_DN_PD_MATCH ((uint16_t)0xB120u)
#define AM_CPU_OPCODE_EOR_W_DN_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_W_DN_PD_MATCH ((uint16_t)0xB160u)

/*
 * EOR.L Dn,(d16,An) (Motorola MC68000 Family Programmer's Reference
 * Manual): EOR's own FOURTH addressing-mode mechanism, Displacement,
 * its own only direction, mirroring AND's own R0157/OR's own R0190
 * write-direction establishment pattern at the identical mechanism
 * (EOR has no separate read-direction Displacement Release, per its
 * own established single-direction shape).
 *
 * From EOR.L Dn,(An)'s own R0211 `MATCH = 0xB190`, Displacement is
 * ea-mode `101` (`+0x18` step from Address Register Indirect's own
 * `010`, i.e. three mode-field steps of `+0x08` each) - re-derived
 * fresh from EOR's own actual `0xB190` base value, cross-checked by
 * direct bit assembly: `1011 000 110 101 000 = 0xB1A8`. `MATCH =
 * 0xB1A8`. `MASK = 0xF1F8`, unchanged.
 *
 * *** GENUINELY NEW FALLIBLE-OPERATION COUNT, CONFIRMED BY DIRECT
 * INSPECTION OF AND'S OWN `handle_and_l_dn_di` BEFORE WRITING ANY
 * CODE: *** EXTENSION-WORD-FIRST READ-MODIFY-WRITE - the 16-bit
 * displacement extension word is read FIRST (fallible operation #1),
 * the effective address is computed (`An + sign_extend(displacement)`,
 * no fallible operation), THEN the destination is read (fallible
 * operation #2) and written (fallible operation #3) at that SAME
 * computed address. THREE FALLIBLE MEMORY OPERATIONS - the first time
 * EOR's own `<ea>` phase has exceeded R0211's own established TWO
 * (destination read, destination write), because Displacement is the
 * first EOR mechanism with an extension word at all. On ANY failure,
 * `cpu` is completely unmodified and `pc` is NOT advanced.
 *
 * CCR reuses EOR.L Dn,(An)'s own R0211 formula unchanged. No A7
 * exception (Displacement has no auto-modify side effect at all -
 * same finding as AND's/OR's own equivalent Release). `pc += 4`
 * (opcode word + one 16-bit displacement extension word). No new ADR.
 * See releases/R0217_CPU_Eor_Displacement/specs/eor_dn_di_semantics.md.
 */
#define AM_CPU_OPCODE_EOR_L_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_L_DN_DI_MATCH ((uint16_t)0xB1A8u)

/*
 * EOR.B Dn,(d16,An) / EOR.W Dn,(d16,An) (Motorola MC68000 Family
 * Programmer's Reference Manual): Displacement's own byte/word wave,
 * its own only direction, mirroring AND's own R0159/OR's own R0192
 * write-direction establishment pattern at the identical mechanism,
 * narrowed to EOR's own always-read-modify-write shape (R0217).
 * Closes EOR's own Displacement mechanism ENTIRELY - a single
 * mechanism closed in just TWO Releases (R0217-R0218) where AND/OR
 * each needed FOUR, since EOR has no separate read-direction wave to
 * also implement.
 *
 * From EOR.B/W Dn,(An)'s own R0212 `MATCH = 0xB110`/`0xB150`, the same
 * `+0x18` ea-mode step R0217 used at `.L` gives `MATCH = 0xB128`
 * (byte) and `MATCH = 0xB168` (word) - re-derived fresh, cross-checked
 * against AND's own actual `AM_CPU_OPCODE_AND_B_DN_DI_MATCH = 0xC128`/
 * `AM_CPU_OPCODE_AND_W_DN_DI_MATCH = 0xC168` for the arithmetic step
 * shape, not for EOR's own numeric result. `MASK = 0xF1F8` for both
 * (identical to R0217's own mask, unchanged).
 *
 * EXTENSION-WORD-FIRST READ-MODIFY-WRITE at narrow width, combining
 * R0217's own THREE-fallible-operation shape (extension word,
 * destination read, destination write) with AND's/OR's own
 * narrow-width write-direction idiom, reused from AND's own R0159/
 * OR's own R0192 finding, applied to EOR's own reversed roles. CCR
 * reuses R0018's own EOR.B/W Dn,Dn formula. NO A7 exception at either
 * size (Displacement has no auto-modify side effect at all - same
 * finding as R0217's own `.L` size).
 *
 * `pc += 4` at both sizes (opcode word + one 16-bit displacement
 * extension word, at every size - the extension word's own presence
 * is independent of operand size). No new ADR.
 * See releases/R0218_CPU_Eor_Displacement_Byte_Word/specs/eor_dn_di_semantics_bw.md.
 */
#define AM_CPU_OPCODE_EOR_B_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_B_DN_DI_MATCH ((uint16_t)0xB128u)
#define AM_CPU_OPCODE_EOR_W_DN_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_W_DN_DI_MATCH ((uint16_t)0xB168u)

/*
 * EOR.L Dn,(d8,An,Xn) (Motorola MC68000 Family Programmer's Reference
 * Manual): EOR's own FIFTH addressing-mode mechanism, Indexed, its own
 * only direction, mirroring AND's own R0161/OR's own equivalent
 * write-direction establishment pattern at the identical mechanism
 * (EOR has no separate read-direction Indexed Release, per its own
 * established single-direction shape).
 *
 * From EOR.L Dn,(An)'s own R0211 `MATCH = 0xB190`, Indexed is ea-mode
 * `110` (`+0x20` step from Address Register Indirect's own `010`,
 * i.e. four mode-field steps of `+0x08` each) - re-derived fresh from
 * EOR's own actual `0xB190` base value, cross-checked against AND's
 * own actual `AM_CPU_OPCODE_AND_L_DN_IX_MATCH = 0xC1B0` (from
 * `0xC190`) for the arithmetic step shape. `MATCH = 0xB1B0`. `MASK =
 * 0xF1F8`, unchanged.
 *
 * BRIEF-EXTENSION-WORD INDEX DECODE, confirmed by direct inspection of
 * AND's own `handle_and_l_dn_ix`: the extension word's own bit 15
 * selects An (1) or Dn (0) as the index register, bits 14-12 select
 * the register number, bit 11 selects long (1) or sign-extended-word
 * (0) index width, and the low byte is a signed 8-bit displacement.
 * `address = An(base) + index_value + disp8`. Combines R0217's own
 * THREE-fallible-operation extension-word-first shape with this
 * index-decode formula. A7 aliasing NOT APPLICABLE to the base role
 * (Indexed has no auto-modify); APPLICABLE to the index role when
 * Xn=A7 (re-confirmed independently, not merely assumed to transfer).
 *
 * CCR reuses EOR.L Dn,(An)'s own R0211 formula unchanged. `pc += 4`
 * (opcode word + one brief extension word). No new ADR.
 * See releases/R0219_CPU_Eor_Indexed/specs/eor_dn_ix_semantics.md.
 */
#define AM_CPU_OPCODE_EOR_L_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_L_DN_IX_MATCH ((uint16_t)0xB1B0u)

/*
 * EOR.B Dn,(d8,An,Xn) / EOR.W Dn,(d8,An,Xn) (Motorola MC68000 Family
 * Programmer's Reference Manual): Indexed's own byte/word wave, its
 * own only direction, mirroring AND's own R0163 write-direction
 * establishment pattern at the identical mechanism, narrowed to EOR's
 * own always-read-modify-write shape (R0217/R0219). Closes EOR's own
 * Indexed mechanism ENTIRELY - a single mechanism closed in just TWO
 * Releases (R0219-R0220) where AND/OR each needed FOUR, since EOR has
 * no separate read-direction wave to also implement.
 *
 * From EOR.B/W Dn,(An)'s own R0212 `MATCH = 0xB110`/`0xB150`, the same
 * `+0x20` ea-mode step R0219 used at `.L` gives `MATCH = 0xB130`
 * (byte) and `MATCH = 0xB170` (word) - re-derived fresh, cross-checked
 * against AND's own actual `AM_CPU_OPCODE_AND_B_DN_IX_MATCH = 0xC130`/
 * `AM_CPU_OPCODE_AND_W_DN_IX_MATCH = 0xC170` (R0163) for the
 * arithmetic step shape, not for EOR's own numeric result. `MASK =
 * 0xF1F8` for both (identical to R0219's own mask, unchanged).
 *
 * Combines R0219's own brief-extension-word index-decode shape with
 * AND's/OR's own narrow-width write-direction idiom, applied to EOR's
 * own reversed roles. THREE fallible Memory operations per size
 * (extension word, destination read, destination write). CCR reuses
 * R0018's own EOR.B/W Dn,Dn formula. NO A7 exception at either size,
 * at either role (base or index) - Indexed has no auto-modify side
 * effect at all, same finding as R0219's own `.L` size.
 *
 * `pc += 4` at both sizes (opcode word + one brief extension word).
 * No new ADR.
 * See releases/R0220_CPU_Eor_Indexed_Byte_Word/specs/eor_dn_ix_semantics_bw.md.
 */
#define AM_CPU_OPCODE_EOR_B_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_B_DN_IX_MATCH ((uint16_t)0xB130u)
#define AM_CPU_OPCODE_EOR_W_DN_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_EOR_W_DN_IX_MATCH ((uint16_t)0xB170u)

/*
 * EOR.L Dn,(xxx).W (Motorola MC68000 Family Programmer's Reference
 * Manual): EOR's own SIXTH addressing-mode mechanism, Absolute Short,
 * its own only direction, mirroring AND's own R0165 write-direction
 * establishment pattern at this same mechanism. EOR has no separate
 * read-direction Absolute Short Release to also implement, per its
 * own established single-direction shape.
 *
 * *** A NEW MASK SHAPE FOR EOR: unlike every prior EOR addressing-mode
 * row (ea-mode 010 through 110), whose own low 3 bits (the An register
 * field) were always WILDCARDED, this mode's own low 3 bits are a
 * SUB-MODE SELECTOR (000 = absolute short, 001 = absolute long, 010/
 * 011 = PC-relative forms, 100 = immediate) - a FIXED part of the
 * pattern, not a variable register - re-verified fresh via direct
 * inspection of AND's own R0164/R0165 finding rather than assumed to
 * transfer merely because both are AND/EOR. `MASK = 0xF1FF` (not
 * `0xF1F8`). ***
 *
 * From EOR.L Dn,(An)'s own R0211 `MATCH = 0xB190`, Absolute Short is
 * ea-mode `111`, sub-mode `000` (`+0x28` step from Address Register
 * Indirect's own `010`, five mode-field steps) - re-derived fresh from
 * EOR's own actual `0xB190` base value, cross-checked against AND's
 * own actual `AM_CPU_OPCODE_AND_L_DN_AW_MATCH = 0xC1B8` (from
 * `0xC190`) for the arithmetic step shape. `MATCH = 0xB1B8`.
 *
 * Combines R0217's/R0219's own extension-word-first read-modify-write
 * ordering with AND's own no-base-register address computation
 * (effective address = sign-extend(16-bit extension word) to 32
 * bits - no `read_address_register` call at all, the first EOR
 * addressing-mode handler with zero register reads for its own
 * address computation). THREE fallible Memory operations (extension
 * word, destination read, destination write), identical count to
 * R0217's/R0219's own finding.
 *
 * A7 ALIASING: NOT APPLICABLE. This is the first EOR addressing mode
 * where this is true by construction (no register operand at all) -
 * a THIRD distinct reason (after "no auto-modify" for Displacement/
 * Indexed) for A7-independence, reused from AND's own R0164/R0165
 * finding.
 *
 * CCR reuses EOR.L Dn,(An)'s own R0211 formula unchanged. `pc += 4`
 * (opcode word + one 16-bit extension word). No new ADR.
 * See releases/R0221_CPU_Eor_Absolute_Short/specs/eor_dn_aw_semantics.md.
 */
#define AM_CPU_OPCODE_EOR_L_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_EOR_L_DN_AW_MATCH ((uint16_t)0xB1B8u)

/*
 * EOR.B Dn,(xxx).W / EOR.W Dn,(xxx).W (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Short's own byte/word wave,
 * its own only direction, mirroring AND's own R0167 write-direction
 * establishment pattern at the identical mechanism, narrowed to EOR's
 * own always-read-modify-write shape (R0221). Closes EOR's own
 * Absolute Short mechanism ENTIRELY - a single mechanism closed in
 * just TWO Releases (R0221-R0222) where AND/OR each needed FOUR,
 * since EOR has no separate read-direction wave to also implement.
 *
 * Same `0xF1FF` MASK shape as R0221 (NOT `0xF1F8` - re-confirmed at
 * byte/word width too). From EOR.B/W Dn,(An)'s own R0212 `MATCH =
 * 0xB110`/`0xB150`, the same `+0x28` ea-mode step R0221 used at `.L`
 * gives `MATCH = 0xB138` (byte) and `MATCH = 0xB178` (word) -
 * re-derived fresh, cross-checked against AND's own actual
 * `AM_CPU_OPCODE_AND_B_DN_AW_MATCH = 0xC138`/
 * `AM_CPU_OPCODE_AND_W_DN_AW_MATCH = 0xC178` (R0167) for the
 * arithmetic step shape, not for EOR's own numeric result.
 *
 * Combines R0221's own no-base-register address computation with the
 * narrow-width write idiom, applied to EOR's own reversed roles. THREE
 * fallible Memory operations per size (extension word, destination
 * read, destination write). CCR reuses R0018's own EOR.B/W Dn,Dn
 * formula. NO A7 exception at either size, by construction (no
 * register operand exists at all, at any size).
 *
 * `pc += 4` at both sizes (opcode word + one 16-bit extension word).
 * No new ADR.
 * See releases/R0222_CPU_Eor_Absolute_Short_Byte_Word/specs/eor_dn_aw_semantics_bw.md.
 */
#define AM_CPU_OPCODE_EOR_B_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_EOR_B_DN_AW_MATCH ((uint16_t)0xB138u)
#define AM_CPU_OPCODE_EOR_W_DN_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_EOR_W_DN_AW_MATCH ((uint16_t)0xB178u)

/*
 * EOR.L Dn,(xxx).L (Motorola MC68000 Family Programmer's Reference
 * Manual): EOR's own SEVENTH and FINAL addressing-mode mechanism,
 * Absolute Long, its own only direction, mirroring AND's own R0169
 * write-direction establishment pattern at this same mechanism. EOR
 * has no separate read-direction Absolute Long Release to also
 * implement, per its own established single-direction shape.
 *
 * Same `0xF1FF` MASK shape as R0221/R0222 (mode 111's own low 3 bits
 * remain a fixed sub-mode selector). From EOR.L Dn,(xxx).W's own
 * R0221 `MATCH = 0xB1B8` (sub-mode `000`), Absolute Long is sub-mode
 * `001` (`+1` step, flipping only the lowest bit) - re-derived fresh
 * from EOR's own actual `0xB1B8` base value, cross-checked against
 * AND's own actual `AM_CPU_OPCODE_AND_L_DN_AL_MATCH = 0xC1B9` (from
 * `0xC1B8`) for the arithmetic step shape. `MATCH = 0xB1B9`.
 *
 * *** RE-VERIFIED, NOT ASSUMED: only TWO fallible Memory operations
 * for the address computation itself is WRONG - THREE total ***, same
 * count as every other EOR write-direction `<ea>` form with an
 * extension word. Confirmed by direct inspection of AND's own
 * `handle_and_l_dn_al`: the 32-bit absolute address is read with a
 * SINGLE `am_memory_read32` call at `pc+2` (already big-endian,
 * most-significant-byte-first, matching the real MC68000's own
 * instruction-stream convention for a 32-bit value spanning two
 * consecutive extension words) - NO sign-extension, since the 32-bit
 * value read directly IS the address (unlike Absolute Short's own
 * 16-bit value). This is fallible operation #1 (address read),
 * followed by the destination read (#2) and destination write (#3) -
 * THREE fallible Memory operations total, identical count to every
 * prior EOR extension-word mechanism (R0217/R0219/R0221).
 *
 * PC advancement: pc += 6 (opcode word + FOUR bytes forming the
 * 32-bit absolute address) - a NEW advancement amount for EOR, never
 * used before in EOR's own history (every prior EOR mechanism used
 * `pc += 2` or `pc += 4`), but already established by AND's own R0169.
 *
 * A7 ALIASING: NOT APPLICABLE, same by-construction reason as
 * Absolute Short (R0221-R0222) - no register operand at all.
 *
 * CCR: IDENTICAL formula to R0211's own finding. No new ADR.
 * See releases/R0223_CPU_Eor_Absolute_Long/specs/eor_dn_al_semantics.md.
 */
#define AM_CPU_OPCODE_EOR_L_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_EOR_L_DN_AL_MATCH ((uint16_t)0xB1B9u)

/*
 * EOR.B Dn,(xxx).L / EOR.W Dn,(xxx).L (Motorola MC68000 Family
 * Programmer's Reference Manual): Absolute Long's own byte/word wave,
 * its own only direction, mirroring AND's own R0171 write-direction
 * establishment pattern at the identical mechanism, narrowed to EOR's
 * own always-read-modify-write shape (R0223). Closes EOR's own
 * Absolute Long mechanism ENTIRELY - a single mechanism closed in
 * just TWO Releases (R0223-R0224) where AND/OR each needed FOUR,
 * since EOR has no separate read-direction wave to also implement.
 *
 * *** THIS RELEASE CLOSES EOR'S OWN ENTIRE ADDRESSING-MODE SURFACE:
 * all SEVEN mechanisms (Address Register Indirect, Postincrement,
 * Predecrement, Displacement, Indexed, Absolute Short, Absolute Long)
 * are now complete at every size EOR supports - the SIXTH of the CPU
 * Architecture milestone's own multi-mnemonic `<ea>` surfaces to close
 * entirely, after MOVE, ADD, SUB, AND, and OR. ***
 *
 * Same `0xF1FF` MASK shape as R0221-R0223. From EOR.B/W Dn,(xxx).W's
 * own R0222 `MATCH = 0xB138`/`0xB178`, the same `+1` sub-mode step
 * R0223 used at `.L` gives `MATCH = 0xB139` (byte) and `MATCH =
 * 0xB179` (word) - re-derived fresh, cross-checked against AND's own
 * actual `AM_CPU_OPCODE_AND_B_DN_AL_MATCH = 0xC139`/
 * `AM_CPU_OPCODE_AND_W_DN_AL_MATCH = 0xC179` (R0171) for the
 * arithmetic step shape, not for EOR's own numeric result.
 *
 * Combines R0223's own single-32-bit-read no-sign-extension address
 * computation with the narrow-width write idiom, applied to EOR's own
 * reversed roles. THREE fallible Memory operations per size (address-
 * word read, destination read, destination write). CCR reuses R0018's
 * own EOR.B/W Dn,Dn formula. NO A7 exception at either size, by
 * construction. NO sign-extension at either size, re-confirmed for
 * the narrow sizes too.
 *
 * `pc += 6` at both sizes - the SAME new advancement amount R0223
 * introduced, not reverting to `+= 4`. No new ADR.
 * See releases/R0224_CPU_Eor_Absolute_Long_Byte_Word/specs/eor_dn_al_semantics_bw.md.
 */
#define AM_CPU_OPCODE_EOR_B_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_EOR_B_DN_AL_MATCH ((uint16_t)0xB139u)
#define AM_CPU_OPCODE_EOR_W_DN_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_EOR_W_DN_AL_MATCH ((uint16_t)0xB179u)

/*
 * ADDQ.L #<data>,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): Quick Add, R0225 - the CPU Architecture milestone's first
 * ADDQ/SUBQ-family instruction, opening the family the same way
 * R0211 opened EOR's own `<ea>` phase (isolated, single mechanism,
 * Gate 0 research performed via direct Musashi source inspection
 * before any code was written).
 *
 * Encoding: 0101 DDD 0SS MMM RRR, where DDD (bits 11-9) is a 3-bit
 * "quick data" field encoding 1-8 (NOT a register) - a value of 0 in
 * the field means 8, not 0 - SS (bits 8-6, with bit 8 fixed at 0 for
 * ADDQ / 1 for SUBQ) selects size (00=byte, 01=word, 10=long), and
 * MMM RRR is an ordinary <ea> field. This Release fixes SS=10 (long)
 * and MMM=000 (Dn direct):
 *
 *   ADDQ.L #<data>,Dn: 0101 ddd 010 000 RRR
 *
 * GENUINELY NEW MASK-DERIVATION RATIONALE, SAME 0xF1F8 SHAPE:
 * confirmed via direct Musashi source inspection (m68k_in.c,
 * `M68KMAKE_OP(addq, 32, ., d)`: `src = (((REG_IR >> 9) - 1) & 7) +
 * 1`) that the quick data value never affects which handler dispatches
 * - only what it computes - so bits 11-9 are wildcarded exactly like a
 * register field, alongside the destination register field (bits
 * 2-0). The resulting bit-shape (`1111 0001 1111 1000` = `0xF1F8`) is
 * IDENTICAL to every prior <ea>-Dn MASK in this project, but for a
 * structurally different reason: a quick-data field, not a second
 * operand register, occupies bits 11-9 here.
 *
 * MATCH = 0x5080 (bits 15-12=0101, 11-9=0 placeholder since
 * wildcarded, 8-6=010 long, 5-3=000 Dn direct, 2-0=0 placeholder).
 * Verified concretely: ADDQ.L #1,D3 (data field=001, dst=011) =
 * 0101 001 010 000 011 = 0x5283. 0x5283 & 0xF1F8 == 0x5080. Y
 *
 * NO MOVEA/ADDA-STYLE ADJACENCY HAZARD, BY DELIBERATE EXCLUSION: mode
 * 001 (address register direct) is the real hardware's own
 * "ADDQ to An" form, which - like MOVEA (R0008/R0009) and ADDA
 * (R0010) - is a structurally different, no-CCR-effect mnemonic this
 * project has consistently left as a tracked, not-yet-implemented gap
 * rather than folding into the same handler. MASK=0xF1F8 fixes the
 * mode field (bits 5-3) at exactly 000, so an ADDQ-to-An-shaped opcode
 * (e.g. mode 001) correctly does not match here - confirmed by a
 * dedicated regression test, the same discipline MOVE.L/ADD.L each
 * applied at their own first Release.
 *
 * CCR: reuses R0010's own ADD.L Dn,Dn formula (`handle_add_l_dn_dn`)
 * exactly - N/Z from the full 32-bit result, V from signed overflow,
 * C from unsigned carry, X mirrors C - with the quick data value
 * (widened to 32 bits, range 1-8) substituted for the second Dn's own
 * value. Confirmed via direct Musashi inspection this is
 * pixel-identical to ADD's own CCR shape (`M68KMAKE_OP(addq, 32, .,
 * d)` computes FLAG_N/FLAG_V/FLAG_X/FLAG_C/FLAG_Z with the exact same
 * formulas as `M68KMAKE_OP(add, 32, rr, .)`).
 *
 * ONE fallible operation: none at all, actually - Dn-direct has no
 * Memory access, matching R0010's own ADD.L Dn,Dn shape exactly.
 * `pc += 2` (opcode word only, no extension words - the quick data is
 * embedded in the opcode word itself, unlike #imm forms which need a
 * separate extension word).
 *
 * No new ADR - the dispatch mechanism (ADR-0007) is untouched, one
 * more table row; the CCR computation reuses R0010's own proven
 * formula unchanged.
 * See releases/R0225_CPU_Addq_Long/specs/addq_semantics.md.
 */
#define AM_CPU_OPCODE_ADDQ_L_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_L_DN_MATCH ((uint16_t)0x5080u)

/*
 * ADDQ.B #<data>,Dn / ADDQ.W #<data>,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0226, the natural "second wave"
 * for ADDQ's own `Dn` destination form, mirroring ADD.L Dn,Dn's own
 * R0010->R0013 "byte/word second wave" precedent exactly. Same
 * general encoding as ADDQ.L #<data>,Dn (R0225) - only the size field
 * (bits 8-6) differs: `000`=byte, `001`=word (`010`=long, already
 * used by ADDQ_L_DN).
 *
 *   ADDQ.B #<data>,Dn: 0101 ddd 000 000 RRR
 *   ADDQ.W #<data>,Dn: 0101 ddd 001 000 RRR
 *
 * Same `0xF1F8` MASK shape as R0225 (quick data field wildcarded
 * alongside the destination register field, for the same reason).
 * `MATCH = 0x5000` (byte) / `MATCH = 0x5040` (word) - re-derived
 * fresh from the encoding formula, verified concretely: ADDQ.B #1,D3
 * (data field=001, dst=011) = 0101 001 000 000 011 = 0x5203.
 * 0x5203 & 0xF1F8 == 0x5000. Y. ADDQ.W #1,D3 = 0x5243.
 * 0x5243 & 0xF1F8 == 0x5040. Y.
 *
 * CCR reuses R0013's own ADD.B/W Dn,Dn formula (NOT R0018's EOR.B/W
 * formula - a genuinely different mnemonic family, watch this
 * citation) - all arithmetic (sum, overflow, carry) computed at the
 * narrow width itself (byte: sign bit 0x80, width 0xFF; word: sign
 * bit 0x8000, width 0xFFFF), not derived from a 32-bit computation,
 * exactly as `handle_add_b_dn_dn`/`handle_add_w_dn_dn` already
 * established. The quick data value is substituted for the second
 * Dn's own value at each width.
 *
 * NO ADDQ-to-An adjacency at BYTE width at all: address registers
 * cannot hold byte quantities on real MC68000 hardware, the same fact
 * MOVE.B's own R0009 and ADD.B's own R0013 each already established
 * for their own mnemonics - mode 001 at byte size is a RESERVED/
 * ILLEGAL pattern, not a real adjacent mnemonic (deferred, unchanged
 * posture, surfaces as AM_ERROR_OPCODE_NOT_IMPLEMENTED here, same as
 * every other unimplemented opcode). At WORD width, the same real
 * "ADDQ to An" adjacency R0225 excluded at `.L` size applies again -
 * MASK=0xF1F8 fixes the mode field (bits 5-3) at exactly 000 for
 * both, so neither case matches here regardless of the underlying
 * reason.
 *
 * NO fallible Memory operation at either size (Dn-direct). `pc += 2`
 * at both sizes, unchanged from R0225. No new ADR.
 * See releases/R0226_CPU_Addq_Byte_Word/specs/addq_semantics_bw.md.
 */
#define AM_CPU_OPCODE_ADDQ_B_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_B_DN_MATCH ((uint16_t)0x5000u)
#define AM_CPU_OPCODE_ADDQ_W_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_W_DN_MATCH ((uint16_t)0x5040u)

/*
 * SUBQ.L #<data>,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): R0227, the mirrored instruction to ADDQ.L #<data>,Dn
 * (R0225), substituting SUB's own CCR formula for ADD's. Reuses the
 * MOST already-proven infrastructure of any candidate considered at
 * R0226's own Gate 0 (identical quick-data-field extraction, identical
 * MASK derivation - only the arithmetic operator and CCR formula
 * differ from ADDQ.L).
 *
 * Same general encoding as ADDQ (Motorola PRM / Musashi
 * `M68KMAKE_OP(subq, ...)`), with bit 8 set (`1`, vs ADDQ's `0`) as
 * the ADDQ/SUBQ discriminator:
 *
 *   SUBQ.L #<data>,Dn: 0101 ddd 110 000 RRR
 *
 * Same `0xF1F8` MASK shape as ADDQ (quick data field wildcarded
 * alongside the destination register field, for the same reason).
 * `MATCH = 0x5180` (bits 15-12=0101, 8-6=110 long+SUBQ, 5-3=000 Dn
 * direct). Verified concretely: SUBQ.L #1,D3 (data field=001, dst=011)
 * = 0101 001 110 000 011 = 0x5383. 0x5383 & 0xF1F8 == 0x5180. Y.
 *
 * OPERAND ORDER, confirmed via direct Musashi inspection
 * (`M68KMAKE_OP(subq, 32, ., d)`: `res = dst - src`, where `dst` is
 * the register's OWN prior value and `src` is the quick data field):
 * `Dn - data -> Dn`, the SAME "destination is the real accumulator"
 * shape `handle_sub_l_dn_dn` (R0011) already established for SUB.L
 * Dn,Dn - not `data - Dn`.
 *
 * CCR reuses R0011's own SUB.L Dn,Dn formula (`handle_sub_l_dn_dn`)
 * exactly - N/Z from the full 32-bit result, V from signed overflow
 * using SUB's own (non-negated) `(a^b)&(a^result)&0x80000000` formula,
 * C from unsigned borrow (`a < b`), X mirrors C - with the quick data
 * value substituted for the source Dn's own value.
 *
 * GENUINELY NEW STRUCTURAL FACT, symmetric to R0225's own ADDQ.L
 * finding, re-derived (not assumed) from SUBQ's own borrow/overflow
 * formulas: V and C can ALSO never both be set by SUBQ.L. Overflow
 * (V=1) requires the destination to be negative (bit 31 set, since the
 * quick data operand is always positive and small); but a negative
 * destination (interpreted as an unsigned value >= 0x80000000) can
 * never be unsigned-less-than a quick data value in [1,8], so borrow
 * (C=1) can never co-occur with overflow. Proven, not merely argued,
 * by a dedicated boundary-sweep regression test mirroring R0225's own.
 *
 * NO MOVEA/ADDA-style adjacency hazard, BY DELIBERATE EXCLUSION -
 * "SUBQ to An" (mode 001) is real hardware's own structurally
 * different, no-CCR-effect form, left as a tracked, not-yet-
 * implemented gap, same posture as ADDQ's own R0225 exclusion.
 *
 * NO fallible Memory operation (Dn-direct). `pc += 2`. No new ADR.
 * See releases/R0227_CPU_Subq_Long/specs/subq_semantics.md.
 */
#define AM_CPU_OPCODE_SUBQ_L_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_L_DN_MATCH ((uint16_t)0x5180u)

/*
 * SUBQ.B #<data>,Dn / SUBQ.W #<data>,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0228, the natural "second wave"
 * for SUBQ's own `Dn` destination form, mirroring ADDQ.L->ADDQ.B/W's
 * own R0225->R0226 precedent exactly. Same general encoding as
 * SUBQ.L #<data>,Dn (R0227) - only the size field (bits 8-6) differs:
 * `100`=byte, `101`=word (`110`=long, already used by SUBQ_L_DN).
 *
 *   SUBQ.B #<data>,Dn: 0101 ddd 100 000 RRR
 *   SUBQ.W #<data>,Dn: 0101 ddd 101 000 RRR
 *
 * Same `0xF1F8` MASK shape as R0227. `MATCH = 0x5100` (byte) /
 * `MATCH = 0x5140` (word) - re-derived fresh, cross-checked against
 * ADDQ.B/W's own actual `0x5000`/`0x5040` (R0226) for the `+0x0100`
 * bit-8 (SUBQ discriminator) step shape. Verified concretely: SUBQ.B
 * #1,D3 (data field=001, dst=011) = 0101 001 100 000 011 = 0x5303.
 * 0x5303 & 0xF1F8 == 0x5100. Y. SUBQ.W #1,D3 = 0x5343.
 * 0x5343 & 0xF1F8 == 0x5140. Y.
 *
 * CCR reuses R0014's own SUB.B/W Dn,Dn formula
 * (`handle_sub_b_dn_dn`/`handle_sub_w_dn_dn` - NOT R0013's ADD
 * formula, NOT R0018's EOR formula, the citation trap flagged and
 * successfully avoided at R0227's own Gate 0) - all arithmetic
 * computed at the narrow width itself, with the quick data value
 * substituted for the source Dn's own value.
 *
 * NO SUBQ-to-An adjacency at BYTE width at all: address registers
 * cannot hold byte quantities on real MC68000 hardware, the same fact
 * ADDQ.B's own R0226 already established for its own mnemonic - mode
 * 001 at byte size is a RESERVED/ILLEGAL pattern, not a real adjacent
 * mnemonic. At WORD width, the real "SUBQ to An" adjacency (mirroring
 * ADDQ's own R0225/R0226 exclusion) applies again - MASK=0xF1F8 fixes
 * the mode field at exactly 000 for both, so neither matches here.
 *
 * NO fallible Memory operation at either size. `pc += 2` at both
 * sizes. No new ADR.
 * See releases/R0228_CPU_Subq_Byte_Word/specs/subq_semantics_bw.md.
 */
#define AM_CPU_OPCODE_SUBQ_B_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_B_DN_MATCH ((uint16_t)0x5100u)
#define AM_CPU_OPCODE_SUBQ_W_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_W_DN_MATCH ((uint16_t)0x5140u)

/*
 * ADDQ.W #<data>,An / ADDQ.L #<data>,An / SUBQ.W #<data>,An /
 * SUBQ.L #<data>,An (Motorola MC68000 Family Programmer's Reference
 * Manual): R0229, this project's FIRST-EVER address-register-
 * destination arithmetic implementation. MOVEA and ADDA have both
 * been deliberately deferred since R0008/R0010 and remain
 * unimplemented (re-confirmed via direct `grep` across this file
 * immediately before this Release, not assumed to still hold) - this
 * Release does NOT change that posture for MOVEA/ADDA/SUBA
 * specifically, but DOES finally implement the structurally simpler
 * "quick" (embedded-immediate) address-register-destination forms,
 * which real hardware treats identically in spirit (no CCR effect at
 * all) but with a far simpler source operand (a 3-bit quick-data
 * field, not a full `<ea>`).
 *
 * Encoding: same general ADDQ/SUBQ format, with mode fixed at `001`
 * (address register direct) instead of `000`:
 *
 *   ADDQ.W #<data>,An: 0101 ddd 001 001 AAA
 *   ADDQ.L #<data>,An: 0101 ddd 010 001 AAA
 *   SUBQ.W #<data>,An: 0101 ddd 101 001 AAA
 *   SUBQ.L #<data>,An: 0101 ddd 110 001 AAA
 *
 * NO BYTE FORM EXISTS AT ALL (re-confirmed, not assumed, from the
 * Motorola PRM / Musashi source): address registers cannot hold byte
 * quantities on real MC68000 hardware, the same fact ADDQ.B's own
 * R0226 and SUBQ.B's own R0228 already established for their own
 * mode-001 exclusions - mode `001` at byte size (`000` size field)
 * remains a RESERVED/ILLEGAL pattern, unrelated to this Release.
 *
 * Same `0xF1F8` MASK shape (quick data field and An register field
 * both wildcarded). `MATCH = 0x5048` (ADDQ.W), `0x5088` (ADDQ.L),
 * `0x5148` (SUBQ.W), `0x5188` (SUBQ.L) - each derived from the
 * corresponding Dn-destination MATCH via the `+0x0008` mode-field
 * step (mode `001` instead of `000`, occupying bits 5-3). Verified
 * concretely: ADDQ.W #1,A3 (data field=001, An=011) =
 * 0101 001 001 001 011 = 0x5253. 0x5253 & 0xF1F8 == 0x5048. Y.
 *
 * *** GENUINELY NEW STRUCTURAL FACT, confirmed via direct Musashi
 * inspection (`M68KMAKE_OP(addq, 16, ., a)` / `(., 32, ., a)`, and
 * the `subq` equivalents): the WORD-size form updates the FULL 32-bit
 * address register, not just its low 16 bits ***. Unlike every
 * Dn-destination `.W` handler in this project (which preserves the
 * destination's stale upper 16 bits), `*r_dst =
 * MASK_OUT_ABOVE_32(*r_dst + quick_data)` operates on the complete
 * 32-bit value for BOTH the `.W` and `.L` forms - real MC68000
 * hardware always manipulates address registers as full 32-bit
 * values; the size field for address-register-destination arithmetic
 * distinguishes only whether a `<ea>`-sourced SOURCE operand would
 * need sign-extension from 16 to 32 bits before the add/subtract, a
 * question that does not even arise here since the quick data source
 * is already a small unsigned value. CONSEQUENCE: `handle_addq_w_an`
 * and `handle_addq_l_an` compute IDENTICALLY - the only difference
 * between the two table rows is which opcode bit pattern dispatches
 * to them, not any difference in arithmetic width. Each is still
 * given its own handler function, per this project's own consistent
 * "one handler per table row" convention (no two table rows share a
 * function pointer anywhere else in this file) - not a shared/
 * parameterized helper, which would be the first instance of that
 * pattern and is not justified by only two callers (Manifest Sec 4.6).
 *
 * *** THE CCR IS COMPLETELY UNTOUCHED - not even N/Z, the first
 * handler in this project's own history to write ZERO flag bits ***.
 * Confirmed via direct Musashi inspection: `M68KMAKE_OP(addq, 16, .,
 * a)`'s own body contains no `FLAG_*` assignment at all, only the
 * register write. This is the genuinely new mechanism this Release
 * exists to establish - every prior handler in this project has
 * always computed N/Z at minimum.
 *
 * Reuses `read_address_register`/`write_address_register` (defined at
 * R0025/R0029) for correct A7/usp/ssp aliasing - the SAME helpers
 * every `<ea>`-mode instruction touching an An register has used
 * since MOVE's own `<ea>` phase began, re-confirmed applicable here
 * unchanged despite this being a destination-register-DIRECT form,
 * not a memory-addressing mode.
 *
 * NO fallible Memory operation at any size (An-direct, no memory
 * access at all). `pc += 2` at both sizes, both mnemonics - no
 * extension words. No new ADR.
 * See releases/R0229_CPU_Addq_Subq_To_An/specs/addq_subq_an_semantics.md.
 */
#define AM_CPU_OPCODE_ADDQ_W_AN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_W_AN_MATCH ((uint16_t)0x5048u)
#define AM_CPU_OPCODE_ADDQ_L_AN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_L_AN_MATCH ((uint16_t)0x5088u)
#define AM_CPU_OPCODE_SUBQ_W_AN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_W_AN_MATCH ((uint16_t)0x5148u)
#define AM_CPU_OPCODE_SUBQ_L_AN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_L_AN_MATCH ((uint16_t)0x5188u)

/*
 * ADDQ.L #<data>,(An) / SUBQ.L #<data>,(An) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0230, opens ADDQ's and SUBQ's own
 * `<ea>` memory-destination phase - the only ADDQ/SUBQ surface left
 * unstarted after R0229's own Dn-direct/An-direct completion. Mirrors
 * EOR's own R0211 establishment pattern for this identical mechanism
 * (Address Register Indirect): a single Release opens the mechanism
 * at `.L` size, both mnemonics bundled together (the same "one shared
 * mechanism, differing only by operator" rationale R0016/R0019's own
 * AND+OR bundling and R0229's own ADDQ+SUBQ-to-An bundling already
 * established).
 *
 * Confirmed via direct Musashi inspection (`M68KMAKE_OP(addq, 32, .,
 * .)` / the `subq` equivalent) that the `<ea>` memory-destination form
 * is read-modify-write with FULL CCR computation - genuinely DIFFERENT
 * from R0229's own An-direct form (which left the CCR completely
 * untouched): `<ea> = <ea> + quick_data` (or `- quick_data` for SUBQ),
 * with N/Z/V/C/X computed exactly as `handle_add_l_dn_dn`'s/
 * `handle_sub_l_dn_dn`'s own R0010/R0011 formulas - the "flag
 * untouched" behavior is specific to the An-DIRECT destination-
 * register form (R0229), not a general ADDQ/SUBQ quality.
 *
 * Encoding: same general format, mode `010` (Address Register
 * Indirect) instead of `000` (Dn direct) or `001` (An direct):
 *
 *   ADDQ.L #<data>,(An): 0101 ddd 010 010 AAA
 *   SUBQ.L #<data>,(An): 0101 ddd 110 010 AAA
 *
 * Same `0xF1F8` MASK shape (quick data field and An register field
 * both wildcarded, mode fixed). `MATCH = 0x5090` (ADDQ.L), `0x5190`
 * (SUBQ.L) - each the corresponding Dn-destination MATCH `+0x0010`
 * (mode `010` instead of `000`, the same mode-step arithmetic EOR's
 * own R0211 established: `mode_value * 8`). Verified concretely:
 * ADDQ.L #1,(A3) (data field=001, An=011) = 0101 001 010 010 011 =
 * 0x5293. 0x5293 & 0xF1F8 == 0x5090. Y.
 *
 * TWO fallible Memory operations (destination read, destination
 * write; no extension word at this mechanism) - the same count EOR's
 * own R0211 and every prior `<ea>`-write-direction mnemonic
 * established at Address Register Indirect.
 *
 * A7 aliasing: NOT APPLICABLE at Address Register Indirect itself (no
 * auto-modify), but APPLICABLE as the base-register role (An could be
 * A7, requiring usp/ssp resolution via `read_address_register`) -
 * re-confirmed, not assumed, the same shape every prior `<ea>`
 * mechanism using an An base register established.
 *
 * `pc += 2`. No new ADR.
 * See releases/R0230_CPU_Addq_Subq_Address_Register_Indirect/specs/.
 */
#define AM_CPU_OPCODE_ADDQ_L_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_L_AI_MATCH ((uint16_t)0x5090u)
#define AM_CPU_OPCODE_SUBQ_L_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_L_AI_MATCH ((uint16_t)0x5190u)

/*
 * ADDQ.B #<data>,(An) / ADDQ.W #<data>,(An) / SUBQ.B #<data>,(An) /
 * SUBQ.W #<data>,(An) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0231, the natural "second wave" for Address Register
 * Indirect - ADDQ's/SUBQ's own `<ea>` phase first mechanism (R0230) -
 * mirroring EOR's own R0211->R0212 precedent for this identical
 * mechanism exactly.
 *
 * Same general encoding as R0230's own `.L` forms - only the size
 * field (bits 8-6) differs: `000`=byte/`001`=word for ADDQ,
 * `100`=byte/`101`=word for SUBQ (`010`=long/ADDQ, `110`=long/SUBQ,
 * already used by R0230's own AI constants):
 *
 *   ADDQ.B #<data>,(An): 0101 ddd 000 010 AAA
 *   ADDQ.W #<data>,(An): 0101 ddd 001 010 AAA
 *   SUBQ.B #<data>,(An): 0101 ddd 100 010 AAA
 *   SUBQ.W #<data>,(An): 0101 ddd 101 010 AAA
 *
 * Same `0xF1F8` MASK shape. `MATCH = 0x5010` (ADDQ.B), `0x5050`
 * (ADDQ.W), `0x5110` (SUBQ.B), `0x5150` (SUBQ.W) - each the
 * corresponding Dn-destination byte/word MATCH (R0226/R0228)
 * `+0x0010` (mode `010` instead of `000`), the same mode-step
 * arithmetic R0230 established at `.L` size. Verified concretely:
 * ADDQ.B #1,(A3) (data field=001, An=011) = 0101 001 000 010 011 =
 * 0x5213. 0x5213 & 0xF1F8 == 0x5010. Y.
 *
 * CCR reuses R0013's own ADD.B/W Dn,Dn partial-width formula
 * (`handle_add_b_dn_dn`/`handle_add_w_dn_dn`) for ADDQ, and R0014's
 * own SUB.B/W formula (`handle_sub_b_dn_dn`/`handle_sub_w_dn_dn`) for
 * SUBQ - NOT R0230's own full-32-bit `<ea>` formula, NOT R0018's EOR
 * formula (the citation trap flagged, and successfully avoided, at
 * R0230's own Gate 0). All arithmetic computed at the narrow width
 * itself (byte: sign bit 0x80, width 0xFF; word: sign bit 0x8000,
 * width 0xFFFF), matching R0226's/R0228's own Dn-direct byte/word
 * idiom exactly, just now reading/writing through `<ea>` instead of a
 * register.
 *
 * TWO fallible Memory operations per size (destination read,
 * destination write; no extension word) - re-confirmed, not assumed,
 * matching EOR's own R0212 finding at this identical mechanism.
 *
 * A7 aliasing: NOT APPLICABLE at Address Register Indirect itself (no
 * auto-modify), but APPLICABLE as the base-register role - reused via
 * `read_address_register`, re-confirmed at each size.
 *
 * `pc += 2` at both sizes, both mnemonics. No new ADR.
 * See releases/R0231_CPU_Addq_Subq_Address_Register_Indirect_Byte_Word/specs/.
 */
#define AM_CPU_OPCODE_ADDQ_B_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_B_AI_MATCH ((uint16_t)0x5010u)
#define AM_CPU_OPCODE_ADDQ_W_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_W_AI_MATCH ((uint16_t)0x5050u)
#define AM_CPU_OPCODE_SUBQ_B_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_B_AI_MATCH ((uint16_t)0x5110u)
#define AM_CPU_OPCODE_SUBQ_W_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_W_AI_MATCH ((uint16_t)0x5150u)

/*
 * ADDQ.L #<data>,(An)+ / SUBQ.L #<data>,(An)+ (Motorola MC68000
 * Family Programmer's Reference Manual): R0232, opens ADDQ's/SUBQ's
 * own second `<ea>` mechanism, Postincrement, mirroring EOR's own
 * R0213 establishment pattern for this identical mechanism exactly.
 *
 * Encoding: mode `011` (Postincrement) instead of `010` (Address
 * Register Indirect):
 *
 *   ADDQ.L #<data>,(An)+: 0101 ddd 010 011 AAA
 *   SUBQ.L #<data>,(An)+: 0101 ddd 110 011 AAA
 *
 * Same `0xF1F8` MASK shape. `MATCH = 0x5098` (ADDQ.L), `0x5198`
 * (SUBQ.L) - each R0230's own AI MATCH `+0x0008` (mode `011` instead
 * of `010`), the same `mode_value * 8` step EOR's own R0213
 * established at this identical mechanism (confirmed via direct
 * inspection: `AM_CPU_OPCODE_EOR_L_DN_PI_MATCH - AM_CPU_OPCODE_EOR_L_
 * DN_AI_MATCH == 0x0008`). Verified concretely: ADDQ.L #1,(A3)+ (data
 * field=001, An=011) = 0101 001 010 011 011 = 0x529B.
 * 0x529B & 0xF1F8 == 0x5098. Y.
 *
 * Read-modify-write at the PRE-increment address, then increment An
 * by 4 ONLY AFTER a successful write - mirrors EOR's own
 * `handle_eor_l_dn_pi` exactly: the address register is NOT
 * incremented if either the destination read or the destination write
 * fails, re-confirmed rather than assumed from AI's own (no
 * auto-modify) shape.
 *
 * CCR reuses R0010's/R0011's own full-32-bit `handle_add_l_dn_dn`/
 * `handle_sub_l_dn_dn` formula, matching R0230's own AI finding (full
 * CCR, NOT the flag-untouched An-direct shape).
 *
 * TWO fallible Memory operations (destination read, destination
 * write; no extension word) - re-confirmed, not assumed, matching
 * EOR's own R0213 finding at this identical mechanism (the
 * write-BACK to the address register itself cannot fail).
 *
 * A7's own postincrement-by-2-not-1 byte-width exception (established
 * at MOVE's own R0033) is NOT APPLICABLE at `.L` size - `.L` always
 * advances by a multiple of 2 regardless, deferred to this
 * mechanism's own byte/word wave where it first becomes observable.
 *
 * `pc += 2`. No new ADR.
 * See releases/R0232_CPU_Addq_Subq_Postincrement/specs/.
 */
#define AM_CPU_OPCODE_ADDQ_L_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_L_PI_MATCH ((uint16_t)0x5098u)
#define AM_CPU_OPCODE_SUBQ_L_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_L_PI_MATCH ((uint16_t)0x5198u)

/*
 * ADDQ.B #<data>,(An)+ / ADDQ.W #<data>,(An)+ / SUBQ.B #<data>,(An)+ /
 * SUBQ.W #<data>,(An)+ (Motorola MC68000 Family Programmer's
 * Reference Manual): R0233, the natural "second wave" for
 * Postincrement, mirroring EOR's own R0213->R0214 precedent for this
 * identical mechanism exactly.
 *
 * Same general encoding as R0232's own `.L` forms - only the size
 * field differs:
 *
 *   ADDQ.B #<data>,(An)+: 0101 ddd 000 011 AAA
 *   ADDQ.W #<data>,(An)+: 0101 ddd 001 011 AAA
 *   SUBQ.B #<data>,(An)+: 0101 ddd 100 011 AAA
 *   SUBQ.W #<data>,(An)+: 0101 ddd 101 011 AAA
 *
 * Same `0xF1F8` MASK shape. `MATCH = 0x5018` (ADDQ.B), `0x5058`
 * (ADDQ.W), `0x5118` (SUBQ.B), `0x5158` (SUBQ.W) - each R0231's own
 * AI byte/word MATCH `+0x0008` (mode `011` instead of `010`), the
 * same mode-step arithmetic R0232 established at `.L` size.
 *
 * CCR reuses R0231's own AI byte/word partial-width formula (which
 * itself reuses R0013's/R0014's own ADD.B/W/SUB.B/W idiom) - NOT
 * R0232's own full-32-bit `.L` formula.
 *
 * *** GENUINELY NEW: A7's own postincrement-by-2-not-1 byte-width
 * exception (established at MOVE's own R0033) first becomes
 * observable for ADDQ/SUBQ here ***. Reuses
 * `postincrement_byte_amount` unchanged (A7 advances by 2 at byte
 * width to preserve word alignment; every other register, A0-A6,
 * advances by exactly 1) - the same helper every prior Postincrement-
 * capable mnemonic's own byte-width wave has reused since R0031.
 * `.W` always advances by exactly 2 for every register including A7,
 * no exception needed there (already a multiple of 2).
 *
 * TWO fallible Memory operations per size, matching R0232's own `.L`
 * finding and EOR's own R0214 finding at this identical mechanism.
 *
 * `pc += 2` at both sizes. No new ADR.
 * See releases/R0233_CPU_Addq_Subq_Postincrement_Byte_Word/specs/.
 */
#define AM_CPU_OPCODE_ADDQ_B_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_B_PI_MATCH ((uint16_t)0x5018u)
#define AM_CPU_OPCODE_ADDQ_W_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_W_PI_MATCH ((uint16_t)0x5058u)
#define AM_CPU_OPCODE_SUBQ_B_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_B_PI_MATCH ((uint16_t)0x5118u)
#define AM_CPU_OPCODE_SUBQ_W_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_W_PI_MATCH ((uint16_t)0x5158u)

/*
 * ADDQ.L #<data>,-(An) / SUBQ.L #<data>,-(An) (Motorola MC68000
 * Family Programmer's Reference Manual): R0234, opens ADDQ's/SUBQ's
 * own third `<ea>` mechanism, Predecrement, mirroring EOR's own R0215
 * establishment pattern for this identical mechanism exactly.
 *
 * Encoding: mode `100` (Predecrement) instead of `011`
 * (Postincrement):
 *
 *   ADDQ.L #<data>,-(An): 0101 ddd 010 100 AAA
 *   SUBQ.L #<data>,-(An): 0101 ddd 110 100 AAA
 *
 * Same `0xF1F8` MASK shape. `MATCH = 0x50A0` (ADDQ.L), `0x51A0`
 * (SUBQ.L) - each R0232's own PI MATCH `+0x0008` (mode `100` instead
 * of `011`), the same `mode_value * 8` step EOR's own R0215
 * established at this identical mechanism (confirmed via direct
 * inspection: `AM_CPU_OPCODE_EOR_L_DN_PD_MATCH - AM_CPU_OPCODE_EOR_L_
 * DN_PI_MATCH == 0x0008`).
 *
 * *** Predecrement is the STRUCTURAL MIRROR of Postincrement, NOT
 * assumed symmetric in every respect - re-derived directly from
 * EOR's own `handle_eor_l_dn_pd` (R0215) ***: the decremented address
 * is computed FIRST (into a local variable, `An - 4`, NOT yet written
 * back to An), then used for the read-modify-write at that
 * ALREADY-decremented address; the decremented value is committed to
 * An only AFTER a successful write. On a destination read OR write
 * failure, An is NOT decremented at all - the same "no partial
 * side effect on failure" shape Postincrement's own R0232 established,
 * confirmed to hold for Predecrement too rather than assumed by
 * mechanical mirror-image reasoning.
 *
 * CCR reuses R0230's own full-32-bit `<ea>` formula, matching every
 * prior mechanism.
 *
 * TWO fallible Memory operations (destination read, destination
 * write; no extension word) - matching every prior mechanism.
 *
 * A7's own predecrement-by-2-not-1 byte-width exception
 * (`predecrement_byte_amount`, established at R0035) is NOT YET
 * OBSERVABLE at `.L` size - deferred to this mechanism's own
 * byte/word wave, the same posture R0232 established for the
 * postincrement exception.
 *
 * `pc += 2`. No new ADR.
 * See releases/R0234_CPU_Addq_Subq_Predecrement/specs/.
 */
#define AM_CPU_OPCODE_ADDQ_L_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_L_PD_MATCH ((uint16_t)0x50A0u)
#define AM_CPU_OPCODE_SUBQ_L_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_L_PD_MATCH ((uint16_t)0x51A0u)

/*
 * ADDQ.B #<data>,-(An) / ADDQ.W #<data>,-(An) / SUBQ.B #<data>,-(An) /
 * SUBQ.W #<data>,-(An) (Motorola MC68000 Family Programmer's
 * Reference Manual): R0235, the natural "second wave" for
 * Predecrement, mirroring EOR's own R0215->R0216 precedent for this
 * identical mechanism exactly. Closes Predecrement entirely for both
 * mnemonics, at all three sizes.
 *
 * Same general encoding as R0234's own `.L` forms - only the size
 * field differs:
 *
 *   ADDQ.B #<data>,-(An): 0101 ddd 000 100 AAA
 *   ADDQ.W #<data>,-(An): 0101 ddd 001 100 AAA
 *   SUBQ.B #<data>,-(An): 0101 ddd 100 100 AAA
 *   SUBQ.W #<data>,-(An): 0101 ddd 101 100 AAA
 *
 * Same `0xF1F8` MASK shape. `MATCH = 0x5020` (ADDQ.B), `0x5060`
 * (ADDQ.W), `0x5120` (SUBQ.B), `0x5160` (SUBQ.W) - each R0233's own
 * PI byte/word MATCH `+0x0008` (mode `100` instead of `011`), the
 * same mode-step arithmetic R0234 established at `.L` size.
 *
 * CCR reuses R0233's own PI byte/word partial-width formula - NOT
 * R0234's own full-32-bit `.L` formula.
 *
 * *** A7's own predecrement-by-2-not-1 byte-width exception
 * (`predecrement_byte_amount`, established at R0035) first becomes
 * observable for ADDQ/SUBQ here ***, re-derived by direct inspection
 * of `handle_eor_b_dn_pd`'s own R0216 usage rather than assumed
 * symmetric to `postincrement_byte_amount`'s own R0233 usage: A7
 * decrements by 2 at byte width to preserve word alignment; every
 * other register decrements by exactly 1. `.W` always decrements by
 * exactly 2 for every register, no exception needed.
 *
 * TWO fallible Memory operations per size, matching R0234's own `.L`
 * finding and EOR's own R0216 finding.
 *
 * `pc += 2` at both sizes. No new ADR.
 * See releases/R0235_CPU_Addq_Subq_Predecrement_Byte_Word/specs/.
 */
#define AM_CPU_OPCODE_ADDQ_B_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_B_PD_MATCH ((uint16_t)0x5020u)
#define AM_CPU_OPCODE_ADDQ_W_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_W_PD_MATCH ((uint16_t)0x5060u)
#define AM_CPU_OPCODE_SUBQ_B_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_B_PD_MATCH ((uint16_t)0x5120u)
#define AM_CPU_OPCODE_SUBQ_W_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_W_PD_MATCH ((uint16_t)0x5160u)

/*
 * ADDQ.L #<data>,(d16,An) / SUBQ.L #<data>,(d16,An) (Motorola MC68000
 * Family Programmer's Reference Manual): R0236, opens ADDQ's/SUBQ's
 * own fourth `<ea>` mechanism, Displacement, mirroring EOR's own
 * R0217 establishment pattern for this identical mechanism exactly.
 *
 * Encoding: mode `101` (Displacement) instead of `100`
 * (Predecrement):
 *
 *   ADDQ.L #<data>,(d16,An): 0101 ddd 010 101 AAA
 *   SUBQ.L #<data>,(d16,An): 0101 ddd 110 101 AAA
 *
 * Same `0xF1F8` MASK shape. `MATCH = 0x50A8` (ADDQ.L), `0x51A8`
 * (SUBQ.L) - each R0234's own PD MATCH `+0x0008` (mode `101` instead
 * of `100`), the same `mode_value * 8` step EOR's own R0217
 * established at this identical mechanism (confirmed via direct
 * inspection: `AM_CPU_OPCODE_EOR_L_DN_DI_MATCH - AM_CPU_OPCODE_EOR_L_
 * DN_PD_MATCH == 0x0008`).
 *
 * *** GENUINELY NEW MECHANISM SHAPE: Displacement is ADDQ's/SUBQ's own
 * FIRST `<ea>` mechanism with an EXTENSION WORD *** - a signed 16-bit
 * displacement, added to An (via `read_address_register`, NOT
 * modified afterward - Displacement has no auto-modify at all) to
 * form the effective address. Mirrors `handle_eor_l_dn_di`'s own
 * R0217 shape exactly: the extension word is read FIRST (at `pc+2`),
 * before the destination is read or written at the computed address.
 *
 * THREE fallible Memory operations (extension-word read, destination
 * read, destination write) - a NEW count for ADDQ/SUBQ, never used
 * before (every prior mechanism needed exactly two), confirmed via
 * direct inspection of EOR's own R0217 finding, not assumed to stay
 * at two.
 *
 * CCR reuses R0230's own full-32-bit `<ea>` formula, matching every
 * prior mechanism.
 *
 * NO auto-modify, so NO A7 byte-width exception applies at all - A7
 * aliasing is APPLICABLE only as the base-register role (same as
 * every prior mechanism), re-confirmed rather than assumed.
 *
 * `pc += 4` (opcode word + one 16-bit extension word) - a NEW value
 * for ADDQ/SUBQ, never used before (every prior mechanism used
 * `pc += 2`).
 *
 * No new ADR. See releases/R0236_CPU_Addq_Subq_Displacement/specs/.
 */
#define AM_CPU_OPCODE_ADDQ_L_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_L_DI_MATCH ((uint16_t)0x50A8u)
#define AM_CPU_OPCODE_SUBQ_L_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_L_DI_MATCH ((uint16_t)0x51A8u)

/*
 * ADDQ.B/W #<data>,(d16,An), SUBQ.B/W #<data>,(d16,An) (Motorola
 * MC68000 Family Programmer's Reference Manual): R0237, the natural
 * "second wave" for Displacement, mirroring EOR's own R0217->R0218
 * precedent - each R0231's own AI byte/word MATCH `+0x0018` (three
 * mode steps: AI(010)->PI(011)->PD(100)->DI(101)), re-confirmed via
 * direct subtraction against EOR's own step:
 * AM_CPU_OPCODE_EOR_B_DN_DI_MATCH - AM_CPU_OPCODE_EOR_B_DN_AI_MATCH ==
 * 0x0018.
 *
 * Combines R0236's own extension-word-first, THREE-fallible-operation
 * shape (extension-word read, destination read, destination write)
 * with R0231's own AI byte/word partial-width CCR idiom (real N/Z/V/C/
 * X computation at narrow width) - re-confirmed at this size, not
 * assumed merely because R0236's own `.L` form reused R0230's formula.
 *
 * NO A7 byte-width exception, re-confirmed at byte/word too:
 * Displacement has no auto-modify at ANY size, so
 * `postincrement_byte_amount`/`predecrement_byte_amount` do not apply
 * here at all - A7 participates only as a base register via
 * `read_address_register`.
 *
 * `pc += 4` (opcode word + one 16-bit extension word), matching
 * R0236's own `.L` finding.
 *
 * No new ADR. See releases/R0237_CPU_Addq_Subq_Displacement_Byte_Word/specs/.
 */
#define AM_CPU_OPCODE_ADDQ_B_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_B_DI_MATCH ((uint16_t)0x5028u)
#define AM_CPU_OPCODE_ADDQ_W_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_W_DI_MATCH ((uint16_t)0x5068u)
#define AM_CPU_OPCODE_SUBQ_B_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_B_DI_MATCH ((uint16_t)0x5128u)
#define AM_CPU_OPCODE_SUBQ_W_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_W_DI_MATCH ((uint16_t)0x5168u)

/*
 * ADDQ.L #<data>,(d8,An,Xn), SUBQ.L #<data>,(d8,An,Xn) (Motorola
 * MC68000 Family Programmer's Reference Manual): R0238, opens
 * Indexed, ADDQ's/SUBQ's own fifth `<ea>` mechanism, mirroring EOR's
 * own R0219 establishment pattern - each R0236's own DI MATCH
 * `+0x0008` (mode `110` instead of `101`), re-confirmed via direct
 * subtraction against EOR's own step:
 * AM_CPU_OPCODE_EOR_L_DN_IX_MATCH - AM_CPU_OPCODE_EOR_L_DN_DI_MATCH ==
 * 0x0008.
 *
 * A MORE COMPLEX "brief extension word" than Displacement's own,
 * re-derived by direct inspection of `handle_eor_l_dn_ix`'s own R0219
 * source: bit 15 selects Dn (0) vs An (1) as the index register, bits
 * 14-12 select which register, bit 11 selects word-sign-extended (0)
 * vs long (1) index size, and bits 7-0 hold an 8-bit displacement
 * (NOT the 16-bit displacement Displacement's own extension word
 * uses). The effective address is `An + index_value + disp8`, computed
 * via an `int64_t` intermediate to avoid signed-overflow UB, matching
 * Displacement's own R0236 approach.
 *
 * STILL THREE fallible Memory operations (extension-word read,
 * destination read, destination write) - the address computation
 * itself (register/immediate arithmetic) is not a Memory operation, so
 * the count does not grow despite Indexed's own greater complexity.
 *
 * CCR reuses R0230's own full-32-bit `<ea>` formula, matching every
 * prior mechanism.
 *
 * NO auto-modify, so NO A7 byte-width exception applies (same
 * reasoning as Displacement's own R0236/R0237 finding) - A7
 * participates only as a base-register OR index-register role, never
 * modified.
 *
 * `pc += 4` (opcode word + one 16-bit brief extension word), matching
 * Displacement's own finding despite the extension word's own greater
 * internal complexity.
 *
 * No new ADR. See releases/R0238_CPU_Addq_Subq_Indexed/specs/.
 */
#define AM_CPU_OPCODE_ADDQ_L_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_L_IX_MATCH ((uint16_t)0x50B0u)
#define AM_CPU_OPCODE_SUBQ_L_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_L_IX_MATCH ((uint16_t)0x51B0u)

/*
 * ADDQ.B/W #<data>,(d8,An,Xn), SUBQ.B/W #<data>,(d8,An,Xn) (Motorola
 * MC68000 Family Programmer's Reference Manual): R0239, the natural
 * "second wave" for Indexed, mirroring EOR's own R0219->R0220
 * precedent - each R0237's own DI byte/word MATCH `+0x0008` (mode
 * `110` instead of `101`), re-confirmed via direct subtraction against
 * EOR's own step: AM_CPU_OPCODE_EOR_B_DN_IX_MATCH -
 * AM_CPU_OPCODE_EOR_B_DN_DI_MATCH == 0x0008.
 *
 * Combines R0238's own brief-extension-word index-decode shape
 * (unchanged at narrower widths - only the destination read/write
 * width narrows) with R0231's own AI byte/word partial-width CCR
 * idiom, re-confirmed at this size, not assumed merely because
 * R0238's own `.L` form reused R0230's formula.
 *
 * NO A7 byte-width exception, re-confirmed at byte/word too, in
 * EITHER role: Indexed has no auto-modify at ANY size, for neither
 * the base register nor the index register.
 *
 * `pc += 4`, matching R0238's own `.L` finding.
 *
 * No new ADR. See releases/R0239_CPU_Addq_Subq_Indexed_Byte_Word/specs/.
 */
#define AM_CPU_OPCODE_ADDQ_B_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_B_IX_MATCH ((uint16_t)0x5030u)
#define AM_CPU_OPCODE_ADDQ_W_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDQ_W_IX_MATCH ((uint16_t)0x5070u)
#define AM_CPU_OPCODE_SUBQ_B_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_B_IX_MATCH ((uint16_t)0x5130u)
#define AM_CPU_OPCODE_SUBQ_W_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBQ_W_IX_MATCH ((uint16_t)0x5170u)

/*
 * ADDQ/SUBQ #<data>,(xxx).W (Absolute Short) and #<data>,(xxx).L
 * (Absolute Long), ALL THREE SIZES, BOTH MNEMONICS (Motorola MC68000
 * Family Programmer's Reference Manual): R0240, closes ADDQ's/SUBQ's
 * own ENTIRE <ea> phase in one batched Release (Francesco's CPU
 * Architecture Release Optimization Protocol, 2026-08-21) - the sixth
 * and seventh of their own seven expected <ea> mechanisms, mirroring
 * EOR's own R0221-R0224 establishment pattern for these two
 * mechanisms exactly.
 *
 * MASK is 0xF1FF here, NOT 0xF1F8: Absolute Short/Long have NO
 * register field at all for the destination (mode 111, register
 * fixed at 000 for AW / 001 for AL) - re-confirmed by direct
 * subtraction against EOR's own step:
 * AM_CPU_OPCODE_EOR_B_DN_AW_MASK == 0xF1FF (not 0xF1F8, EOR's own
 * every prior <ea> mechanism's mask).
 *
 * Absolute Short: ONE 16-bit extension word, SIGN-EXTENDED to form
 * the 32-bit address (re-derived from handle_eor_l_dn_aw's own R0221
 * source, not assumed - unlike Absolute Long, this one sign-extends).
 * pc += 4.
 *
 * Absolute Long: TWO 16-bit extension words read as ONE 32-bit value
 * via am_memory_read32 (NO sign-extension needed - it is already a
 * full 32-bit address), re-derived from handle_eor_l_dn_al's own
 * R0223 source. pc += 6 - a NEW value, never used before in ADDQ's/
 * SUBQ's own history (every prior mechanism used pc += 2 or += 4).
 *
 * BOTH mechanisms: THREE fallible Memory operations (extension-word
 * read, destination read, destination write), matching Displacement's
 * and Indexed's own count. NO register operand of ANY kind for the
 * destination - no base register, no index register, hence NO A7
 * aliasing surface whatsoever, the simplest <ea> shape of all seven
 * mechanisms. CCR reuses R0230's own full-32-bit formula at .L and
 * R0231's own AI byte/word partial-width idiom at .B/.W, matching
 * every prior mechanism.
 *
 * No new ADR. See releases/R0240_CPU_Addq_Subq_Absolute_Short_Long/specs/.
 */
#define AM_CPU_OPCODE_ADDQ_B_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDQ_B_AW_MATCH ((uint16_t)0x5038u)
#define AM_CPU_OPCODE_ADDQ_W_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDQ_W_AW_MATCH ((uint16_t)0x5078u)
#define AM_CPU_OPCODE_ADDQ_L_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDQ_L_AW_MATCH ((uint16_t)0x50B8u)
#define AM_CPU_OPCODE_SUBQ_B_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBQ_B_AW_MATCH ((uint16_t)0x5138u)
#define AM_CPU_OPCODE_SUBQ_W_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBQ_W_AW_MATCH ((uint16_t)0x5178u)
#define AM_CPU_OPCODE_SUBQ_L_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBQ_L_AW_MATCH ((uint16_t)0x51B8u)
#define AM_CPU_OPCODE_ADDQ_B_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDQ_B_AL_MATCH ((uint16_t)0x5039u)
#define AM_CPU_OPCODE_ADDQ_W_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDQ_W_AL_MATCH ((uint16_t)0x5079u)
#define AM_CPU_OPCODE_ADDQ_L_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDQ_L_AL_MATCH ((uint16_t)0x50B9u)
#define AM_CPU_OPCODE_SUBQ_B_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBQ_B_AL_MATCH ((uint16_t)0x5139u)
#define AM_CPU_OPCODE_SUBQ_W_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBQ_W_AL_MATCH ((uint16_t)0x5179u)
#define AM_CPU_OPCODE_SUBQ_L_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBQ_L_AL_MATCH ((uint16_t)0x51B9u)

/*
 * LEA <ea>,An (Load Effective Address) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0241, the FIRST Release of a
 * genuinely new instruction family since ADDQ/SUBQ opened at R0225 -
 * scoped per Francesco's CPU Architecture Release Optimization
 * Protocol as a new-architecture mechanism (isolated own release), but
 * batched across ALL SEVEN of its own valid "control" addressing
 * submodes at once, since every submode's own address computation is
 * already fully proven by MOVE's/ADD's/ADDQ's/EOR's own prior work and
 * LEA introduces no new addressing-mode machinery of its own.
 *
 * Encoding: 0100 aaa 111 mmm rrr - `aaa` (bits 11-9) is the
 * DESTINATION address register (wildcarded), the fixed `111` at bits
 * 8-6 is LEA's own "opmode" field (distinguishing it from every other
 * 0100-prefixed instruction, none of which are implemented in this
 * project yet), `mmm rrr` is the SOURCE <ea>. Cross-checked against
 * two well-known real-hardware opcode values: `LEA (A0),A0 = 0x41D0`
 * (mode 010, register 000) and `LEA (xxx).W,A0 = 0x41F8` (mode 111,
 * register 000) - both match this derivation exactly.
 *
 * LEA is the SIMPLEST instruction shape yet in this project's own
 * history: it computes an effective address and stores it directly
 * into An - it NEVER reads or writes the destination through Memory,
 * and NEVER touches the CCR at all (re-confirmed via Musashi: LEA
 * affects no flags). Only `<ea>` MODES THAT COMPUTE AN ADDRESS WITHOUT
 * READING THROUGH IT are valid sources ("control" addressing modes):
 * Address Register Indirect (AI), Displacement (DI), Indexed (IX),
 * Absolute Short (AW), Absolute Long (AL), PC-relative Displacement
 * (PCDI), and PC-relative Indexed (PCIX) - Dn/An-direct,
 * Postincrement, Predecrement, and Immediate are all permanently
 * invalid as a LEA source (no MASK/MATCH defined for them here).
 *
 * AI has ZERO fallible Memory operations (no extension word at all) -
 * the first instruction in this project's own history where a
 * successful decode can be GUARANTEED never to fail. DI/IX/AW/PCDI/
 * PCIX have exactly ONE fallible operation (their own extension-word
 * read); AL has ONE (a single 32-bit read covering both extension
 * words). `pc` advances by 2 (AI), 4 (DI/IX/AW/PCDI/PCIX), or 6 (AL) -
 * matching the exact per-submode advancement already proven at
 * R0230-R0240 and MOVE's own R0053/R0055 PC-relative establishment.
 *
 * PCDI/PCIX reuse `cpu->pc + 2` (the address of the extension word
 * itself, NOT the opcode address) as their own base, re-derived from
 * `handle_move_l_pcdi_dn`'s/`handle_move_l_pcix_dn`'s own R0053/R0055
 * shape, not assumed.
 *
 * The destination An is always written via `write_address_register`
 * (correct usp/ssp aliasing in either privilege mode); any base/index
 * register READ during address computation uses `read_address_register`
 * unchanged - LEA never writes back to a source register.
 *
 * New mnemonic, new file: `tests/machine/test_cpu_lea.c`, new
 * `test_cpu_lea` executable (CMakeLists.txt).
 *
 * No new ADR. See releases/R0241_CPU_Lea/specs/.
 */
#define AM_CPU_OPCODE_LEA_AI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LEA_AI_MATCH  ((uint16_t)0x41D0u)
#define AM_CPU_OPCODE_LEA_DI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LEA_DI_MATCH  ((uint16_t)0x41E8u)
#define AM_CPU_OPCODE_LEA_IX_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LEA_IX_MATCH  ((uint16_t)0x41F0u)
#define AM_CPU_OPCODE_LEA_AW_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_LEA_AW_MATCH  ((uint16_t)0x41F8u)
#define AM_CPU_OPCODE_LEA_AL_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_LEA_AL_MATCH  ((uint16_t)0x41F9u)
#define AM_CPU_OPCODE_LEA_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_LEA_PCDI_MATCH ((uint16_t)0x41FAu)
#define AM_CPU_OPCODE_LEA_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_LEA_PCIX_MATCH ((uint16_t)0x41FBu)

/*
 * CHK.W Dy,Dx (Motorola MC68000 Family Programmer's Reference
 * Manual): R0298. Occupies opmode `110` in the same `0100 xxx ooo
 * mmmrrr` row LEA's own opmode `111` already occupies (R0241) -
 * `xxx` is the DESTINATION register `Dx` (the value being bounds-
 * checked), `mmmrrr` is the SOURCE `<ea>` (the upper bound). Base
 * (`Dx`=0, source=`Dy`=0, mode=`000`=Dn-direct): `0100 000 110 000
 * 000 = 0x4180`. Same `0xF1F8` Dn,Dn mask shape ADD/SUB/AND/OR/ADDX/
 * SUBX/ABCD/SBCD already established. Confirmed collision-free
 * against LEA's own lowest populated slot (`AI` at `0x41D0` - LEA has
 * no Dn-direct source at all, since an address can never be computed
 * FROM a data register's own value) by a proactive grep before any
 * code was written.
 *
 * **Scoped conservatively to `Dy,Dx` only this Release** - CHK's own
 * source is architecturally a general READ-ONLY twelve-form `<ea>`
 * (Dn, An-direct is invalid as a bounds source per the manual, but
 * every genuine memory/immediate/PC-relative form is legal), the same
 * breadth CMPA's/MOVEA's own R0261/R0263 source `<ea>` already
 * proved out - but CHK's own MECHANISM (a conditional trap comparing
 * a register against zero and an upper bound) is genuinely new,
 * unrelated to anything already implemented, so per the CPU Release
 * Optimization Protocol's own "scope conservatively when a genuinely
 * new mechanism is introduced" clause, this Release proves the
 * mechanism out on the simplest source form first - the same
 * "register-direct source first, memory forms later" precedent this
 * codebase has followed for essentially every multi-form family
 * (ADD/SUB/AND/OR/CMP all started as `Dn,Dn`).
 *
 * Semantics: `value` = the signed low WORD of `Dx` (CHK is always
 * word-sized on real MC68000 hardware - no `.L` form exists until
 * 68020+, architecturally out of this project's own target scope, not
 * a deferral); `bound` = the signed low word of the source. If `value
 * < 0`, TRAP vector 6 with `N` SET. If `value > bound`, TRAP vector 6
 * with `N` CLEARED. Otherwise (`0 <= value <= bound`), a genuine
 * no-op beyond advancing `pc` by 2. Reuses `am_cpu_raise_exception`
 * and TRAP's/TRAPV's own already-established "push the NEXT
 * instruction's address" convention when it actually traps.
 *
 * **CCR resolution - this codebase's own documented choice for a
 * conditionally-defined field**: the Motorola manual defines `N`
 * ONLY in the two trapping cases (as above) and calls it, along with
 * `Z`/`V`/`C`, "Undefined" in the no-trap case; `Z`/`V`/`C` are
 * "Undefined" in EVERY case, trap or not; `X` is explicitly "Not
 * affected" always. Unlike ABCD/SBCD/NBCD's own resolution (R0293),
 * which actively computed a deterministic value for its own
 * always-executed CCR update, this Release chooses the OTHER
 * defensible resolution: `N`/`Z`/`V`/`C` are left COMPLETELY UNTOUCHED
 * whenever the manual does not give them a defined value for the
 * ACTUAL outcome that occurred - `N` is written ONLY when a trap
 * actually fires (matching the manual's own real rule for that case);
 * in the no-trap case, NOTHING is touched beyond `pc`, treating
 * "Undefined" the same way `X`'s own explicit "Not affected" is
 * already treated everywhere else in this codebase. This differs from
 * ABCD/SBCD/NBCD's own choice because THEIR own CCR update happens on
 * every single execution regardless of outcome (a value must be
 * written every time), while CHK's own control flow already has a
 * natural "sometimes nothing happens" branch ABCD/SBCD/NBCD never had
 * - "leave it alone" is a coherent option here that was not available
 * there.
 *
 * Full atomicity on the trap path: `N` is computed into a local
 * variable and only committed to `sr` immediately before calling
 * `am_cpu_raise_exception`; both `pc` and `sr` are restored to their
 * own pre-instruction values if the exception raise itself fails (the
 * vector-table read), preserving the same "cpu completely untouched
 * on failure" invariant every fallible handler in this codebase
 * honors.
 *
 * NO NEW ADR: reuses `am_cpu_raise_exception` (ADR-0009) and the
 * dispatch mechanism (ADR-0007) - one more table row.
 */
#define AM_CPU_OPCODE_CHK_W_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CHK_W_MATCH ((uint16_t)0x4180u)

/*
 * CHK.W <ea>,Dx - the remaining ten source addressing forms
 * (Motorola MC68000 Family Programmer's Reference Manual): R0299,
 * closing out the scope R0298's own Gate 0 deliberately deferred once
 * the conditional-trap-on-bounds mechanism was proven via `Dy,Dx`
 * alone. Same `+0x10`-per-mode ladder every general read-only source
 * `<ea>` family in this codebase already uses (CMPA's own R0263
 * constants cross-checked directly: `AM_CPU_OPCODE_CMPA_W_AI_MATCH`
 * through `_IMM_MATCH` share the identical `+0x10`/`+0x18`/`+0x20`/
 * `+0x28`/`+0x30`/`+0x38`/`+0x39`/`+0x3A`/`+0x3B`/`+0x3C` offsets
 * applied here to CHK's own `0x4180` base instead of CMPA's own
 * `0xB0C0`). An-direct is the ONE addressing mode explicitly EXCLUDED
 * from CHK's own legal source set (a bounds value must be an actual
 * data value, not an address register's own contents) - no MASK/
 * MATCH pair is defined for it here, the identical "some modes are
 * permanently invalid, not merely deferred" posture LEA's own R0241
 * doc comment already established for its own excluded modes.
 * Confirmed collision-free against LEA's own adjacent opmode `111`
 * range (`0x41D0`-`0x41FB`, entirely above this Release's own highest
 * slot, IMM at `0x41BC`) by a proactive grep before any code was
 * written.
 *
 * Semantics, CCR resolution, and the full-atomicity trap-path
 * discipline are ALL identical to R0298's own `Dy,Dx` form - only the
 * SOURCE operand's own addressing-mode computation differs; the
 * destination register field (`Dx`, bits 11-9) and the bounds-compare/
 * conditional-trap logic itself are copied verbatim from `handle_chk_
 * w`, the same "one proven mechanism, many source forms" pattern
 * CMPA's/MOVEA's own memory-form waves already established.
 *
 * NO NEW ADR: reuses `am_cpu_raise_exception` (ADR-0009) and the
 * dispatch mechanism (ADR-0007) - ten more table rows.
 */
#define AM_CPU_OPCODE_CHK_W_AI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CHK_W_AI_MATCH  ((uint16_t)0x4190u)
#define AM_CPU_OPCODE_CHK_W_PI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CHK_W_PI_MATCH  ((uint16_t)0x4198u)
#define AM_CPU_OPCODE_CHK_W_PD_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CHK_W_PD_MATCH  ((uint16_t)0x41A0u)
#define AM_CPU_OPCODE_CHK_W_DI_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CHK_W_DI_MATCH  ((uint16_t)0x41A8u)
#define AM_CPU_OPCODE_CHK_W_IX_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CHK_W_IX_MATCH  ((uint16_t)0x41B0u)
#define AM_CPU_OPCODE_CHK_W_AW_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CHK_W_AW_MATCH  ((uint16_t)0x41B8u)
#define AM_CPU_OPCODE_CHK_W_AL_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CHK_W_AL_MATCH  ((uint16_t)0x41B9u)
#define AM_CPU_OPCODE_CHK_W_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CHK_W_PCDI_MATCH ((uint16_t)0x41BAu)
#define AM_CPU_OPCODE_CHK_W_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CHK_W_PCIX_MATCH ((uint16_t)0x41BBu)
#define AM_CPU_OPCODE_CHK_W_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CHK_W_IMM_MATCH  ((uint16_t)0x41BCu)

/*
 * PEA <ea> (Push Effective Address) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0242, the natural companion to
 * LEA (R0241) - computes the exact same seven "control" addressing
 * submodes, but PUSHES the result onto the current stack (A7) instead
 * of storing it into an arbitrary An. Scoped per the CPU Architecture
 * Release Optimization Protocol as the union of two already-proven
 * mechanisms (LEA's own R0241 address computation, BSR's own R0022
 * stack-push discipline), batched across all seven submodes in one
 * Release.
 *
 * Encoding: `0100 1000 01 mmm rrr` - fixed `0100100001` (10 bits,
 * unlike LEA's own `aaa` field, PEA has NO destination-register field
 * at all, since the destination is always A7), `mmm rrr` is the
 * source <ea>. Cross-checked against the well-known real-hardware
 * opcode value `PEA (A0) = 0x4850` (mode 010, register 000) - matches
 * this derivation exactly.
 *
 * MASK is 0xFFF8 for AI/DI/IX (register wildcarded, same shape as
 * every prior mechanism's own read-direction row) and 0xFFFF for
 * AW/AL/PCDI/PCIX (no register field varies at all - a single exact
 * opcode value per submode, the same shape as a fixed-encoding
 * instruction like NOP/RTS).
 *
 * Each submode's own effective-address formula is reused byte-for-
 * byte unchanged from `handle_lea_ai`/`handle_lea_di`/`handle_lea_ix`/
 * `handle_lea_aw`/`handle_lea_al`/`handle_lea_pcdi`/`handle_lea_pcix`'s
 * own R0241 shape. The push itself reuses `handle_bsr`'s own R0022
 * discipline exactly: `am_cpu_get_a7`/`am_cpu_set_a7` (NOT
 * `read_address_register`/`write_address_register` - A7 is always the
 * CURRENT stack pointer, resolved to usp/ssp by privilege mode, with
 * no register-number field to extract), decrement by 4 BEFORE the
 * write, and commit the new A7 only AFTER a successful
 * `am_memory_write32` - on any failure (extension-word read OR the
 * push itself), cpu is left completely unmodified, A7 included.
 *
 * `pc` advances by the exact same per-submode amount LEA's own R0241
 * established (2/4/4/4/6/4/4 for AI/DI/IX/AW/AL/PCDI/PCIX
 * respectively) - the push itself never affects `pc` beyond that.
 *
 * PEA never touches the CCR, matching LEA's own R0241 finding.
 *
 * New mnemonic, new file: `tests/machine/test_cpu_pea.c`, new
 * `test_cpu_pea` executable (CMakeLists.txt).
 *
 * No new ADR. See releases/R0242_CPU_Pea/specs/.
 */
#define AM_CPU_OPCODE_PEA_AI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_PEA_AI_MATCH   ((uint16_t)0x4850u)
#define AM_CPU_OPCODE_PEA_DI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_PEA_DI_MATCH   ((uint16_t)0x4868u)
#define AM_CPU_OPCODE_PEA_IX_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_PEA_IX_MATCH   ((uint16_t)0x4870u)
#define AM_CPU_OPCODE_PEA_AW_MASK    ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_PEA_AW_MATCH   ((uint16_t)0x4878u)
#define AM_CPU_OPCODE_PEA_AL_MASK    ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_PEA_AL_MATCH   ((uint16_t)0x4879u)
#define AM_CPU_OPCODE_PEA_PCDI_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_PEA_PCDI_MATCH ((uint16_t)0x487Au)
#define AM_CPU_OPCODE_PEA_PCIX_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_PEA_PCIX_MATCH ((uint16_t)0x487Bu)

/*
 * JSR <ea>, JMP <ea> (Motorola MC68000 Family Programmer's Reference
 * Manual): R0288. Both are "control address" instructions - they
 * compute an effective address and do something with it, never
 * reading or writing the addressed location's own data - the same
 * shape LEA (R0021, writes the address into An) and PEA (R0021,
 * pushes the address) already established. Bundled together
 * following the same "complementary pair in one Release" precedent
 * BSR+RTS (R0022) and ILLEGAL+RTE (R0279) already set: JSR's own
 * "push then jump" is the direct complementary half of RTS's own
 * already-implemented "pop then jump," even though RTS itself
 * predates this Release and is not part of it.
 *
 * Both reuse the IDENTICAL seven-form control-addressing-mode set
 * (AI, DI, IX, AW, AL, PCDI, PCIX) LEA/PEA already established -
 * Dn/An-direct/postincrement/predecrement/immediate are all
 * architecturally excluded, the same "you cannot compute the
 * effective address of a register or an immediate value" reasoning
 * LEA's/PEA's own R0021 doc comment already states.
 *
 *   JSR <ea>: 0100 1110 10 mmmrrr   (base 0x4E80)
 *   JMP <ea>: 0100 1110 11 mmmrrr   (base 0x4EC0)
 *
 * Each base plus the IDENTICAL per-mode offset ladder LEA's/PEA's own
 * already-frozen constants establish (AI=+0x10, DI=+0x28, IX=+0x30,
 * AW=+0x38 MASK=0xFFFF, AL=+0x39 MASK=0xFFFF, PCDI=+0x3A MASK=0xFFFF,
 * PCIX=+0x3B MASK=0xFFFF) - cross-checked bit-for-bit against PEA's
 * own already-frozen AI/DI/IX/AW/AL/PCDI/PCIX MATCH values before any
 * new constant was written, since JSR/JMP share PEA's own shape (no
 * destination-register field), not LEA's own (which has one).
 *
 *   JSR (An):       MASK 0xFFF8, MATCH 0x4E90
 *   JSR (d16,An):   MASK 0xFFF8, MATCH 0x4EA8
 *   JSR (d8,An,Xn): MASK 0xFFF8, MATCH 0x4EB0
 *   JSR (xxx).W:    MASK 0xFFFF, MATCH 0x4EB8
 *   JSR (xxx).L:    MASK 0xFFFF, MATCH 0x4EB9
 *   JSR (d16,PC):   MASK 0xFFFF, MATCH 0x4EBA
 *   JSR (d8,PC,Xn): MASK 0xFFFF, MATCH 0x4EBB
 *
 *   JMP (An):       MASK 0xFFF8, MATCH 0x4ED0
 *   JMP (d16,An):   MASK 0xFFF8, MATCH 0x4EE8
 *   JMP (d8,An,Xn): MASK 0xFFF8, MATCH 0x4EF0
 *   JMP (xxx).W:    MASK 0xFFFF, MATCH 0x4EF8
 *   JMP (xxx).L:    MASK 0xFFFF, MATCH 0x4EF9
 *   JMP (d16,PC):   MASK 0xFFFF, MATCH 0x4EFA
 *   JMP (d8,PC,Xn): MASK 0xFFFF, MATCH 0x4EFB
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source/test tree for the full
 * `0x4E80`-`0x4EFF` range. Found ZERO existing constants, handlers,
 * or literal test opcodes in this range. No overlap with the already-
 * implemented/reserved `0x4E70`-`0x4E77` single-word-opcode sub-range
 * (RESET/NOP/STOP/RTE/RTS/TRAPV/RTR) or MOVE USP's own `0x4E60`-
 * `0x4E6F` range (R0283) - both sit entirely below `0x4E80`.
 *
 * *** JMP: `cpu->pc` is set DIRECTLY to the computed effective
 * address - a REPLACEMENT, not an addition. *** LEA's own handlers
 * compute the identical address but always finish with `cpu->pc +=
 * N`, since LEA writes the address into An, not into pc itself. This
 * codebase's own branch handlers (`handle_bra`/`handle_bsr`/
 * `resolve_conditional_branch`) already establish the "assign
 * cpu->pc directly, do not add" shape - JMP is the first instruction
 * to combine THAT pc-update shape with LEA's own <ea>-computation
 * ladder (rather than a PC-relative displacement). Each `handle_jmp_*`
 * is its own same-suffixed `handle_lea_*` counterpart with the
 * `write_address_register` call removed and the trailing `cpu->pc +=
 * N` replaced by `cpu->pc = address;`.
 *
 * *** JSR: pushes the return address (the address of the instruction
 * immediately following JSR's own FULL length, including any
 * extension words for the specific form used - i.e. `cpu->pc + N`,
 * the same N each form's own `handle_lea_*`/`handle_pea_*`
 * counterpart already adds) onto the CURRENT stack via
 * `am_cpu_get_a7`/`am_cpu_set_a7` - the ordinary current-mode-
 * dependent alias BSR/PEA already use, deliberately NOT
 * `am_cpu_raise_exception`'s own explicit-ssp-targeting (JSR is an
 * ordinary subroutine call, not an exception; conflating the two
 * would be a real bug, not a style choice). THEN sets `cpu->pc` to
 * the computed <ea> (not the return address). Each `handle_jsr_*` is
 * its own same-suffixed `handle_pea_*` counterpart (address
 * computation + push sequence) with the pushed value changed from the
 * computed <ea> to `cpu->pc + N`, and the trailing `cpu->pc += N`
 * replaced by `cpu->pc = address;`.
 *
 * No new ADR. See releases/R0288_CPU_Program_Control_Jmp_Jsr/specs/.
 */
#define AM_CPU_OPCODE_JSR_AI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_JSR_AI_MATCH   ((uint16_t)0x4E90u)
#define AM_CPU_OPCODE_JSR_DI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_JSR_DI_MATCH   ((uint16_t)0x4EA8u)
#define AM_CPU_OPCODE_JSR_IX_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_JSR_IX_MATCH   ((uint16_t)0x4EB0u)
#define AM_CPU_OPCODE_JSR_AW_MASK    ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_JSR_AW_MATCH   ((uint16_t)0x4EB8u)
#define AM_CPU_OPCODE_JSR_AL_MASK    ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_JSR_AL_MATCH   ((uint16_t)0x4EB9u)
#define AM_CPU_OPCODE_JSR_PCDI_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_JSR_PCDI_MATCH ((uint16_t)0x4EBAu)
#define AM_CPU_OPCODE_JSR_PCIX_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_JSR_PCIX_MATCH ((uint16_t)0x4EBBu)
#define AM_CPU_OPCODE_JMP_AI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_JMP_AI_MATCH   ((uint16_t)0x4ED0u)
#define AM_CPU_OPCODE_JMP_DI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_JMP_DI_MATCH   ((uint16_t)0x4EE8u)
#define AM_CPU_OPCODE_JMP_IX_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_JMP_IX_MATCH   ((uint16_t)0x4EF0u)
#define AM_CPU_OPCODE_JMP_AW_MASK    ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_JMP_AW_MATCH   ((uint16_t)0x4EF8u)
#define AM_CPU_OPCODE_JMP_AL_MASK    ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_JMP_AL_MATCH   ((uint16_t)0x4EF9u)
#define AM_CPU_OPCODE_JMP_PCDI_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_JMP_PCDI_MATCH ((uint16_t)0x4EFAu)
#define AM_CPU_OPCODE_JMP_PCIX_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_JMP_PCIX_MATCH ((uint16_t)0x4EFBu)

/*
 * BTST/BCHG/BCLR/BSET Dn,Dn (Bit Manipulation, register bit-number
 * form, Dn destination) (Motorola MC68000 Family Programmer's
 * Reference Manual): R0243, the FIRST Release of a genuinely new
 * instruction family since LEA/PEA - scoped per the CPU Architecture
 * Release Optimization Protocol as an isolated release (new
 * architecture: a bit-level operation with a CCR shape no prior
 * mnemonic in this project has used), batched across all four
 * mnemonics at once since they share an identical structure and
 * differ only in their own 2-bit opmode field and their own
 * bit-modification rule.
 *
 * Encoding: `0000 sss 1 oo mmm rrr` - `sss` (bits 11-9) is the bit-
 * number SOURCE register (wildcarded), the fixed bit 8 = `1`
 * distinguishes this register-bit-number form from the immediate-
 * bit-number form (NOT implemented this Release), `oo` (bits 7-6)
 * selects the mnemonic (`00`=BTST, `01`=BCHG, `10`=BCLR, `11`=BSET),
 * `mmm` (bits 5-3) = `000` fixed (Data Register Direct destination
 * mode, the ONLY destination mode this Release implements), `rrr`
 * (bits 2-0) is the destination register (wildcarded). Cross-checked
 * against the well-known real-hardware opcode value
 * `BTST D1,D0 = 0x0300` (bit-number register = D1, destination = D0)
 * - matches this derivation exactly. `MASK = 0xF1F8` - the same
 * wildcard-shape this project has used throughout for "one 3-bit
 * field at bits 11-9, one 3-bit field at bits 2-0, everything else
 * fixed", even though here BOTH wildcarded fields are register
 * numbers rather than a quick-data value and a destination register.
 *
 * *** GENUINELY NEW CCR SHAPE: Z is set from the TESTED BIT's own
 * PRE-MODIFICATION value, not from the result being zero ***. Per the
 * Programmer's Reference Manual: "Z: Set if the bit tested is zero.
 * Cleared otherwise. N, V, C: Not affected." This is the first
 * mnemonic in this project's own history where Z's own definition is
 * NOT "the result equals zero" - `set_nz_flags` is NOT reused here,
 * since it would compute Z from the WRONG value (the modified result,
 * not the tested bit) and would incorrectly touch N (never affected).
 * A dedicated `set_z_flag_from_tested_bit` helper is introduced
 * instead.
 *
 * The bit number is taken MODULO 32 for a Dn destination (the full
 * 32-bit register width) - re-confirmed against the Programmer's
 * Reference Manual's own "modulo the operand length" rule, not
 * assumed to be modulo 8 (which applies only to Memory `<ea>`
 * destinations, permanently out of this Release's own scope).
 *
 * BTST reads the bit and modifies nothing. BCHG complements the
 * tested bit. BCLR clears it. BSET sets it - each computed from the
 * SAME pre-modification bit value Z is set from, ensuring Z always
 * reflects the ORIGINAL bit even though BCHG/BCLR/BSET also modify
 * the destination register.
 *
 * New mnemonic family, new file: `tests/machine/test_cpu_btst.c` and
 * separate files per mnemonic (matching the "new mnemonic, new file"
 * precedent), new executables (CMakeLists.txt).
 *
 * No new ADR. See releases/R0243_CPU_Bit_Manipulation_Register/specs/.
 */
#define AM_CPU_OPCODE_BTST_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BTST_DN_DN_MATCH ((uint16_t)0x0100u)
#define AM_CPU_OPCODE_BCHG_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCHG_DN_DN_MATCH ((uint16_t)0x0140u)
#define AM_CPU_OPCODE_BCLR_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCLR_DN_DN_MATCH ((uint16_t)0x0180u)
#define AM_CPU_OPCODE_BSET_DN_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BSET_DN_DN_MATCH ((uint16_t)0x01C0u)

/*
 * BTST/BCHG/BCLR/BSET #<data>,Dn (Bit Manipulation, immediate
 * bit-number form, Dn destination) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0244, the natural "second wave"
 * for Bit Manipulation, mirroring R0243's own register-bit-number
 * establishment - reads the bit number from a 16-bit extension word
 * (only the low byte is meaningful) instead of a source register.
 *
 * Encoding: `0000 1000 oo mmm rrr` - the fixed `0000100 0` (bits
 * 15-8, note bit 8 = `0` here, distinguishing this form from R0243's
 * own register form where bit 8 = `1`) replaces R0243's own wildcarded
 * `sss` bit-number-register field entirely - there is no register
 * field for the bit number in this form at all, since it comes from
 * the extension word instead. `mmm rrr` = `000 rrr` (Data Register
 * Direct, the ONLY destination mode this Release implements, `rrr`
 * wildcarded). Cross-checked against the well-known real-hardware
 * opcode value `BTST #0,D0 = 0x0800` - matches this derivation
 * exactly. `MASK = 0xFFF8` - only the destination register field is
 * wildcarded now (3 bits), a NEW mask shape for this family (R0243's
 * own register form wildcarded 6 bits total across two fields).
 *
 * `pc += 4` (opcode word + one 16-bit extension word) - a NEW value
 * for this family, R0243's own register form used `pc += 2`.
 *
 * Every other fact re-confirmed unchanged from R0243's own
 * establishment: Z is set from the tested bit's own PRE-modification
 * value (reusing `set_z_flag_from_tested_bit` unchanged), N/V/C
 * unaffected, bit number modulo 32 for the Dn destination width
 * (re-confirmed, not assumed - the extension word's own bit number is
 * taken modulo 32 the same way R0243's own register-supplied bit
 * number was).
 *
 * No new ADR. See releases/R0244_CPU_Bit_Manipulation_Immediate/specs/.
 */
#define AM_CPU_OPCODE_BTST_IMM_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BTST_IMM_DN_MATCH ((uint16_t)0x0800u)
#define AM_CPU_OPCODE_BCHG_IMM_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCHG_IMM_DN_MATCH ((uint16_t)0x0840u)
#define AM_CPU_OPCODE_BCLR_IMM_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCLR_IMM_DN_MATCH ((uint16_t)0x0880u)
#define AM_CPU_OPCODE_BSET_IMM_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BSET_IMM_DN_MATCH ((uint16_t)0x08C0u)

/*
 * BTST/BCHG/BCLR/BSET Dn,(An) (Bit Manipulation, register bit-number
 * form, Address Register Indirect destination, `.B` size only)
 * (Motorola MC68000 Family Programmer's Reference Manual): R0253, the
 * FIRST Memory `<ea>` destination form for Bit Manipulation - every
 * prior Bit Manipulation Release (R0243, R0244) targeted Dn only.
 * Reuses the exact same `0000 sss 1 tt mmm rrr` table shape R0243's
 * own register-bit-number form established, with `mmm` no longer
 * fixed at `000` (Dn) - here it is `010` (Address Register Indirect),
 * `rrr` now the address register `An` (wildcarded) instead of a data
 * register.
 *
 * `AM_CPU_OPCODE_{BTST,BCHG,BCLR,BSET}_AI_MASK = 0xF1F8` - the SAME
 * mask shape R0243's own Dn form used (wildcard bits 11-9 for the
 * bit-number source register, wildcard bits 2-0 for the destination
 * register - here `An` instead of `Dn`), since the mode field (bits
 * 5-3) is still fully fixed, just at a different fixed value (`010`
 * instead of `000`). `MATCH` is each mnemonic's own Dn-form MATCH
 * with the mode field changed: `AM_CPU_OPCODE_BTST_AI_MATCH =
 * 0x0110`, `BCHG_AI_MATCH = 0x0150`, `BCLR_AI_MATCH = 0x0190`,
 * `BSET_AI_MATCH = 0x01D0`. Cross-checked against a well-known
 * real-hardware opcode value with the bit-number source register
 * explicitly ORed in: `BTST D1,(A0) = (0x0110 | (1 << 9)) = 0x0310`.
 *
 * GENUINELY NEW relative to every prior Bit Manipulation Release:
 *
 * - **Bit number modulo 8, not modulo 32** - re-derived directly from
 *   Musashi's own `btst,8,r`/`bchg,8,r`/`bclr,8,r`/`bset,8,r`
 *   handlers (`mask = 1 << (DX & 7)`), since the destination is now a
 *   single BYTE in memory, not a 32-bit register. Re-confirmed, not
 *   assumed to transfer merely because the source-register-holds-the-
 *   bit-number mechanic is otherwise identical to R0243's own Dn
 *   form.
 * - **The FIRST fallible operation in this family for BTST** (which
 *   had NO fallible operation at all in its own Dn form, R0243) -
 *   reading the destination byte from Memory can now fail.
 * - **BCHG/BCLR/BSET now perform a genuine Memory read-modify-write**,
 *   reusing the exact same "read destination, compute, write
 *   destination, commit only after both succeed" idiom ADDQ's/SUBQ's
 *   own R0230 `<ea>` Releases established (`handle_addq_b_ai`'s own
 *   shape), applied here to a bit-test-and-modify operation instead
 *   of an arithmetic one.
 * - **Address computed via `read_address_register` alone, no
 *   extension word** - Address Register Indirect's own simplest
 *   addressing shape, matching LEA's/PEA's own AI submode and ADDQ's/
 *   SUBQ's own Ai form.
 *
 * Every other fact re-confirmed unchanged from R0243's own
 * establishment: Z is set from the tested bit's own PRE-modification
 * value (reusing `set_z_flag_from_tested_bit` unchanged, now sourced
 * from the Memory byte read rather than a register read); N/V/C
 * unaffected.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for `0x0110`/`0x0150`/
 * `0x0190`/`0x01D0`. Found ZERO existing constants or handlers in
 * this range.
 *
 * New files: `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
 * `test_cpu_bclr.c`/`test_cpu_bset.c` are EXTENDED IN PLACE (not
 * forked), matching R0244's own extension convention for this same
 * family.
 *
 * No new ADR. See releases/R0253_CPU_Bit_Manipulation_Memory_Ai/specs/.
 */
#define AM_CPU_OPCODE_BTST_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BTST_AI_MATCH ((uint16_t)0x0110u)
#define AM_CPU_OPCODE_BCHG_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCHG_AI_MATCH ((uint16_t)0x0150u)
#define AM_CPU_OPCODE_BCLR_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCLR_AI_MATCH ((uint16_t)0x0190u)
#define AM_CPU_OPCODE_BSET_AI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BSET_AI_MATCH ((uint16_t)0x01D0u)

/*
 * BTST/BCHG/BCLR/BSET Dn,<ea> - remaining data-alterable Memory `<ea>`
 * submodes (Post-Increment, Pre-Decrement, Displacement, Indexed,
 * Absolute Short, Absolute Long) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0254, batches all six remaining
 * submodes across all four mnemonics in one Release (24 handlers),
 * now that R0253's own Address Register Indirect submode has proven
 * the "combine Bit Manipulation's own register-bit-number source with
 * ADDQ's/SUBQ's own Memory `<ea>` read-modify-write idiom" pattern
 * with zero test-authoring bugs - matching R0240's own aggressive
 * ADDQ/SUBQ `<ea>` batching precedent, per the Release Optimization
 * Protocol's own "batch aggressively once a pattern is proven"
 * guidance.
 *
 * Reuses ADDQ.B's/SUBQ.B's own already-frozen R0230-R0240 mode-field
 * values and MASK shapes verbatim (the mode field lives at the same
 * bit position, 5-3, in both instruction families): `PI = 011`,
 * `PD = 100`, `DI = 101`, `IX = 110`, `AW = 111` with `rrr = 000`
 * (`MASK = 0xF1FF`, no register field wildcarded), `AL = 111` with
 * `rrr = 001` (`MASK = 0xF1FF`). `MATCH` for each submode/mnemonic
 * pair is that mnemonic's own Dn-form MATCH with the mode field's own
 * bit pattern ORed in, exactly as R0253's own AI submode derived
 * `0x0010`: `PI` adds `0x0018`, `PD` adds `0x0020`, `DI` adds
 * `0x0028`, `IX` adds `0x0030`, `AW` adds `0x0038`, `AL` adds
 * `0x0039`. Cross-checked against a well-known real-hardware opcode
 * value: `BTST D1,(A0)+ = (0x0100 | 0x0018 | (1 << 9)) = 0x0318`.
 *
 * Only two of BCLR/BSET/BCHG/BTST's own five per-submode facts needed
 * ANY re-derivation beyond R0253's own establishment, and both were
 * already fully proven there - the addressing computation itself
 * (base address, displacement, extension-word layout, index scaling,
 * absolute address width) and the "read destination, compute, write
 * destination, commit only after both succeed" idiom are copied
 * VERBATIM from ADDQ.B's own R0230-R0240 handlers for the
 * corresponding submode, substituting the bit-test-and-modify
 * computation for the arithmetic one. Bit number remains modulo 8
 * (R0253's own finding, unchanged - the destination is still always a
 * single byte for every submode). Z continues to be set from the
 * tested bit's own PRE-modification value; N/V/C unaffected.
 *
 * PC-relative control addressing (`(d16,PC)`, `(d8,PC,Xn)`) is
 * explicitly EXCLUDED from this batch, matching ADDQ's/SUBQ's own
 * scope - those modes are read-only and cannot serve as a
 * BCHG/BCLR/BSET destination at all (only BTST could theoretically
 * use them, since it never writes back), and are deliberately left
 * for a future Release's own dedicated Gate 0 rather than assumed
 * safe to batch here without independent verification.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all 24 of this Release's
 * own new opcode values. Found ZERO existing constants or handlers in
 * this range.
 *
 * No new files - `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
 * `test_cpu_bclr.c`/`test_cpu_bset.c` are EXTENDED IN PLACE again,
 * matching R0253's own extension convention.
 *
 * No new ADR. See releases/R0254_CPU_Bit_Manipulation_Memory_Ea/specs/.
 */
#define AM_CPU_OPCODE_BTST_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BTST_PI_MATCH ((uint16_t)0x0118u)
#define AM_CPU_OPCODE_BTST_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BTST_PD_MATCH ((uint16_t)0x0120u)
#define AM_CPU_OPCODE_BTST_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BTST_DI_MATCH ((uint16_t)0x0128u)
#define AM_CPU_OPCODE_BTST_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BTST_IX_MATCH ((uint16_t)0x0130u)
#define AM_CPU_OPCODE_BTST_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_BTST_AW_MATCH ((uint16_t)0x0138u)
#define AM_CPU_OPCODE_BTST_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_BTST_AL_MATCH ((uint16_t)0x0139u)

#define AM_CPU_OPCODE_BCHG_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCHG_PI_MATCH ((uint16_t)0x0158u)
#define AM_CPU_OPCODE_BCHG_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCHG_PD_MATCH ((uint16_t)0x0160u)
#define AM_CPU_OPCODE_BCHG_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCHG_DI_MATCH ((uint16_t)0x0168u)
#define AM_CPU_OPCODE_BCHG_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCHG_IX_MATCH ((uint16_t)0x0170u)
#define AM_CPU_OPCODE_BCHG_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_BCHG_AW_MATCH ((uint16_t)0x0178u)
#define AM_CPU_OPCODE_BCHG_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_BCHG_AL_MATCH ((uint16_t)0x0179u)

#define AM_CPU_OPCODE_BCLR_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCLR_PI_MATCH ((uint16_t)0x0198u)
#define AM_CPU_OPCODE_BCLR_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCLR_PD_MATCH ((uint16_t)0x01A0u)
#define AM_CPU_OPCODE_BCLR_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCLR_DI_MATCH ((uint16_t)0x01A8u)
#define AM_CPU_OPCODE_BCLR_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BCLR_IX_MATCH ((uint16_t)0x01B0u)
#define AM_CPU_OPCODE_BCLR_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_BCLR_AW_MATCH ((uint16_t)0x01B8u)
#define AM_CPU_OPCODE_BCLR_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_BCLR_AL_MATCH ((uint16_t)0x01B9u)

#define AM_CPU_OPCODE_BSET_PI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BSET_PI_MATCH ((uint16_t)0x01D8u)
#define AM_CPU_OPCODE_BSET_PD_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BSET_PD_MATCH ((uint16_t)0x01E0u)
#define AM_CPU_OPCODE_BSET_DI_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BSET_DI_MATCH ((uint16_t)0x01E8u)
#define AM_CPU_OPCODE_BSET_IX_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_BSET_IX_MATCH ((uint16_t)0x01F0u)
#define AM_CPU_OPCODE_BSET_AW_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_BSET_AW_MATCH ((uint16_t)0x01F8u)
#define AM_CPU_OPCODE_BSET_AL_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_BSET_AL_MATCH ((uint16_t)0x01F9u)

/*
 * BTST/BCHG/BCLR/BSET #<data>,(An) (Bit Manipulation, immediate
 * bit-number form, Address Register Indirect Memory destination)
 * (Motorola MC68000 Family Programmer's Reference Manual): R0255,
 * combines R0244's own immediate-bit-number mechanic (bit number read
 * from a 16-bit extension word, only the low byte meaningful) with
 * R0253's own Memory `<ea>` destination mechanic - the first Release
 * where BOTH mechanics apply to the SAME instruction. Scoped
 * CONSERVATIVELY to ONLY the Address Register Indirect submode (not
 * all seven Memory `<ea>` submodes at once), per the Release
 * Optimization Protocol's own "scope conservatively when genuinely
 * new architecture is introduced" guidance - see below for what is
 * genuinely new here.
 *
 * Encoding: `0000 1000 tt mmm rrr` - the SAME fixed `0000 1000`
 * pattern (bits 15-8) R0244's own Dn form established (no
 * bit-number-source register field exists for the immediate form at
 * all), with the mode field (bits 5-3) now `010` (Address Register
 * Indirect) instead of `000` (Dn). `AM_CPU_OPCODE_BTST_IMM_AI_MATCH =
 * (AM_CPU_OPCODE_BTST_IMM_DN_MATCH | 0x0010) = 0x0810`,
 * `BCHG_IMM_AI_MATCH = 0x0850`, `BCLR_IMM_AI_MATCH = 0x0890`,
 * `BSET_IMM_AI_MATCH = 0x08D0`. `MASK = 0xFFF8` - the SAME mask R0244's
 * own Dn form used (only the destination register field, `rrr`, is
 * wildcarded - here holding `An` instead of `Dn`), since there is no
 * source-register field to wildcard for the immediate form at all.
 *
 * GENUINELY NEW: TWO extension words, in a specific order, re-derived
 * directly from Musashi's own `btst,8,s`/`bchg,8,s`/`bclr,8,s`/
 * `bset,8,s` reference handlers (`OPER_I_8()` - the bit-number
 * extension word - is read BEFORE `M68KMAKE_GET_OPER_AY_8` - the `<ea>`
 * computation - in every one of the four handlers). The bit-number
 * extension word ALWAYS immediately follows the opcode word,
 * regardless of which addressing mode the destination uses - standard
 * MC68000 convention ("immediate data always immediately follows the
 * opcode word, before any other extension words"). For the AI submode
 * specifically (no addressing-mode extension word of its own,
 * matching R0253's own AI finding), this means exactly ONE extension
 * word total: `pc += 4` (opcode word + the bit-number extension word),
 * the SAME `pc` advancement R0244's own Dn form used - a coincidence
 * of AI's own lack of addressing extension words, not evidence that
 * the two-extension-word ordering itself is untested; the ordering
 * fact only becomes independently observable once a submode with its
 * OWN extension word (Displacement, Indexed, Absolute Short/Long) is
 * implemented, deferred to a future Release.
 *
 * Bit number remains modulo 8 (R0253's own finding, unchanged - the
 * destination is still a single byte). Z continues to be set from the
 * tested bit's own PRE-modification value; N/V/C unaffected. The
 * address itself is computed via `read_address_register` alone (no
 * addressing extension word of its own), matching R0253's own AI
 * finding exactly.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for `0x0810`/`0x0850`/
 * `0x0890`/`0x08D0`. Found ZERO existing constants or handlers in
 * this range.
 *
 * No new files - `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
 * `test_cpu_bclr.c`/`test_cpu_bset.c` are EXTENDED IN PLACE again.
 *
 * No new ADR. See releases/R0255_CPU_Bit_Manipulation_Immediate_Memory_Ai/specs/.
 */
#define AM_CPU_OPCODE_BTST_IMM_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BTST_IMM_AI_MATCH ((uint16_t)0x0810u)
#define AM_CPU_OPCODE_BCHG_IMM_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCHG_IMM_AI_MATCH ((uint16_t)0x0850u)
#define AM_CPU_OPCODE_BCLR_IMM_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCLR_IMM_AI_MATCH ((uint16_t)0x0890u)
#define AM_CPU_OPCODE_BSET_IMM_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BSET_IMM_AI_MATCH ((uint16_t)0x08D0u)

/*
 * BTST/BCHG/BCLR/BSET #<data>,<ea> - remaining data-alterable Memory
 * `<ea>` submodes for the immediate bit-number form (Post-Increment,
 * Pre-Decrement, Displacement, Indexed, Absolute Short, Absolute
 * Long) (Motorola MC68000 Family Programmer's Reference Manual):
 * R0256, completes Bit Manipulation's own immediate-bit-number source
 * across every data-alterable destination mode, mirroring R0254's own
 * six-submode batch for the register-bit-number form - now that
 * R0255's own AI submode proved the "immediate-bit-number plus Memory
 * `<ea>`" combination introduces no interaction effects.
 *
 * Reuses the SAME mode-field offsets R0254's own register-form batch
 * established (`PI = +0x0018`, `PD = +0x0020`, `DI = +0x0028`,
 * `IX = +0x0030`, `AW = +0x0038` with `MASK = 0xFFFF`,
 * `AL = +0x0039` with `MASK = 0xFFFF`), applied here to the
 * immediate form's own Dn-base MATCH values instead of the register
 * form's own. `MASK = 0xFFF8` for PI/PD/DI/IX (only the destination
 * register field, `rrr`, is wildcarded - there is no bit-number
 * source register field for the immediate form at all).
 *
 * GENUINELY NEW relative to R0255's own AI-only scope: this batch
 * includes the FIRST submodes with their OWN addressing extension
 * word(s) - Displacement, Indexed, Absolute Short, and Absolute
 * Long - finally exercising the two-extension-word ORDERING R0255's
 * own AI submode could not independently prove (AI has no addressing
 * extension word of its own). Re-confirmed directly from Musashi's
 * own `btst,8,s`/`bchg,8,s`/`bclr,8,s`/`bset,8,s` handlers: the bit-
 * number extension word is read FIRST, unconditionally, before the
 * `<ea>` computation begins - so for every submode in this batch, the
 * bit-number word occupies `pc + 2` and the addressing-mode's own
 * extension word(s) begin at `pc + 4`. Resulting `pc` advancement:
 * `PI`/`PD` (no addressing extension word) `+= 4` (matching AI's own
 * R0255 value); `DI`/`IX`/`AW` (one addressing extension word)
 * `+= 6`; `AL` (a 32-bit absolute address, four bytes) `+= 8`.
 *
 * Every other fact re-confirmed unchanged from R0253's/R0254's/
 * R0255's own establishment: bit number modulo 8; Z set from the
 * tested bit's own PRE-modification value; N/V/C unaffected; the
 * addressing computation and read/write sequencing for each submode
 * copied verbatim from the corresponding ADDQ.B handler
 * (R0230-R0240), now preceded by the bit-number extension-word read
 * rather than following a register read.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all 24 of this
 * Release's own new opcode values. Found ZERO existing constants or
 * handlers in this range.
 *
 * No new files - `tests/machine/test_cpu_btst.c`/`test_cpu_bchg.c`/
 * `test_cpu_bclr.c`/`test_cpu_bset.c` are EXTENDED IN PLACE again.
 *
 * No new ADR. See releases/R0256_CPU_Bit_Manipulation_Immediate_Memory_Ea/specs/.
 */
#define AM_CPU_OPCODE_BTST_IMM_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BTST_IMM_PI_MATCH ((uint16_t)0x0818u)
#define AM_CPU_OPCODE_BTST_IMM_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BTST_IMM_PD_MATCH ((uint16_t)0x0820u)
#define AM_CPU_OPCODE_BTST_IMM_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BTST_IMM_DI_MATCH ((uint16_t)0x0828u)
#define AM_CPU_OPCODE_BTST_IMM_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BTST_IMM_IX_MATCH ((uint16_t)0x0830u)
#define AM_CPU_OPCODE_BTST_IMM_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_BTST_IMM_AW_MATCH ((uint16_t)0x0838u)
#define AM_CPU_OPCODE_BTST_IMM_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_BTST_IMM_AL_MATCH ((uint16_t)0x0839u)

#define AM_CPU_OPCODE_BCHG_IMM_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCHG_IMM_PI_MATCH ((uint16_t)0x0858u)
#define AM_CPU_OPCODE_BCHG_IMM_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCHG_IMM_PD_MATCH ((uint16_t)0x0860u)
#define AM_CPU_OPCODE_BCHG_IMM_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCHG_IMM_DI_MATCH ((uint16_t)0x0868u)
#define AM_CPU_OPCODE_BCHG_IMM_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCHG_IMM_IX_MATCH ((uint16_t)0x0870u)
#define AM_CPU_OPCODE_BCHG_IMM_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_BCHG_IMM_AW_MATCH ((uint16_t)0x0878u)
#define AM_CPU_OPCODE_BCHG_IMM_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_BCHG_IMM_AL_MATCH ((uint16_t)0x0879u)

#define AM_CPU_OPCODE_BCLR_IMM_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCLR_IMM_PI_MATCH ((uint16_t)0x0898u)
#define AM_CPU_OPCODE_BCLR_IMM_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCLR_IMM_PD_MATCH ((uint16_t)0x08A0u)
#define AM_CPU_OPCODE_BCLR_IMM_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCLR_IMM_DI_MATCH ((uint16_t)0x08A8u)
#define AM_CPU_OPCODE_BCLR_IMM_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BCLR_IMM_IX_MATCH ((uint16_t)0x08B0u)
#define AM_CPU_OPCODE_BCLR_IMM_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_BCLR_IMM_AW_MATCH ((uint16_t)0x08B8u)
#define AM_CPU_OPCODE_BCLR_IMM_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_BCLR_IMM_AL_MATCH ((uint16_t)0x08B9u)

#define AM_CPU_OPCODE_BSET_IMM_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BSET_IMM_PI_MATCH ((uint16_t)0x08D8u)
#define AM_CPU_OPCODE_BSET_IMM_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BSET_IMM_PD_MATCH ((uint16_t)0x08E0u)
#define AM_CPU_OPCODE_BSET_IMM_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BSET_IMM_DI_MATCH ((uint16_t)0x08E8u)
#define AM_CPU_OPCODE_BSET_IMM_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_BSET_IMM_IX_MATCH ((uint16_t)0x08F0u)
#define AM_CPU_OPCODE_BSET_IMM_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_BSET_IMM_AW_MATCH ((uint16_t)0x08F8u)
#define AM_CPU_OPCODE_BSET_IMM_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_BSET_IMM_AL_MATCH ((uint16_t)0x08F9u)

/*
 * BTST Dn,(d16,PC) / BTST Dn,(d8,PC,Xn) / BTST #<data>,(d16,PC) /
 * BTST #<data>,(d8,PC,Xn) (Bit Manipulation, PC-relative control
 * addressing source) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0257, closes Bit Manipulation's own LAST remaining gap.
 * PC-relative addressing is READ-ONLY - it cannot serve as a
 * BCHG/BCLR/BSET destination at all, since those mnemonics require a
 * genuine Memory WRITE (already explicitly excluded from R0254's own
 * and R0256's own batches). BTST alone never writes back, so it alone
 * can legally use these two submodes as its own source - confirmed by
 * Musashi's own `btst,8,r`/`btst,8,s` handlers, which are generic
 * templates instantiated across every valid addressing mode for BTST,
 * including PC-relative, unlike BCHG's/BCLR's/BSET's own handlers.
 *
 * Reuses LEA's/PEA's own already-proven PC-relative base-address
 * computation VERBATIM (`base = cpu->pc + 2u`, the address of the
 * extension word itself, established at R0241/R0242 and re-derived
 * from MOVE's own R0053/R0055 handlers before that) - no new
 * addressing mechanism of any kind, only a new mnemonic reusing it.
 *
 * Encoding: mode `111`, register `010` (PCDI) or `011` (PCIX) - the
 * SAME mode/register bit pattern LEA's/PEA's own PCDI/PCIX submodes
 * use, applied here to Bit Manipulation's own `0000 sss 1 tt mmm rrr`
 * (register bit-number source) and `0000 1000 tt mmm rrr` (immediate
 * bit-number source) shapes.
 *
 * Register-source form: `AM_CPU_OPCODE_BTST_PCDI_MASK = 0xF1FF`
 * (only the bit-number source register, bits 11-9, is wildcarded -
 * there is no destination register field at all for PC-relative
 * addressing), `AM_CPU_OPCODE_BTST_PCDI_MATCH = 0x013A`
 * (`AM_CPU_OPCODE_BTST_DN_DN_MATCH | 0x003A`, where `0x003A` is
 * `(0b111 << 3) | 0b010`). `AM_CPU_OPCODE_BTST_PCIX_MATCH = 0x013B`
 * (`| 0b011`).
 *
 * Immediate-source form: `AM_CPU_OPCODE_BTST_IMM_PCDI_MASK = 0xFFFF`
 * (fully fixed - there is no bit-number source register field for the
 * immediate form at all, matching PEA's/R0254's own AW/AL MASK
 * shape), `AM_CPU_OPCODE_BTST_IMM_PCDI_MATCH = 0x083A`
 * (`AM_CPU_OPCODE_BTST_IMM_DN_MATCH | 0x003A`).
 * `AM_CPU_OPCODE_BTST_IMM_PCIX_MATCH = 0x083B`.
 *
 * `pc` advancement, re-derived per bit-number source rather than
 * assumed to match across both: the REGISTER form has no bit-number
 * extension word at all (the bit number comes from a Dn register), so
 * `pc += 4` for both PCDI and PCIX (opcode word + one addressing
 * extension word), matching LEA's/PEA's own R0241/R0242 finding
 * exactly. The IMMEDIATE form's own bit-number extension word
 * (R0244's own mechanic) is read FIRST at `pc + 2`, then the
 * addressing extension word follows at `pc + 4` (R0255's/R0256's own
 * established ordering), giving `pc += 6` for both PCDI and PCIX
 * there - one MORE extension word than the register form, for the
 * same two submodes.
 *
 * Bit number remains modulo 8 (matching every Memory `<ea>` form
 * since R0253); Z is set from the tested bit's own PRE-modification
 * value; N/V/C unaffected - BTST never writes, so there is no
 * read-modify-write idiom here, only a read.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for `0x013A`/`0x013B`/
 * `0x083A`/`0x083B`. Found ZERO existing constants or handlers in
 * this range.
 *
 * No new files - `tests/machine/test_cpu_btst.c` is EXTENDED IN PLACE
 * again (the only Bit Manipulation test file touched by this Release,
 * since BCHG/BCLR/BSET have no PC-relative form at all).
 *
 * No new ADR. See releases/R0257_CPU_Bit_Manipulation_Pc_Relative/specs/.
 */
#define AM_CPU_OPCODE_BTST_PCDI_MASK      ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_BTST_PCDI_MATCH     ((uint16_t)0x013Au)
#define AM_CPU_OPCODE_BTST_PCIX_MASK      ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_BTST_PCIX_MATCH     ((uint16_t)0x013Bu)
#define AM_CPU_OPCODE_BTST_IMM_PCDI_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_BTST_IMM_PCDI_MATCH ((uint16_t)0x083Au)
#define AM_CPU_OPCODE_BTST_IMM_PCIX_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_BTST_IMM_PCIX_MATCH ((uint16_t)0x083Bu)

/*
 * ASL/ASR #<data>,Dn (Arithmetic Shift Left/Right, quick-immediate
 * count, Dn destination, `.L` size only) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0245, opens the Shift/Rotate
 * family - the largest remaining unscoped mnemonic family in this
 * milestone. Scoped per the CPU Architecture Release Optimization
 * Protocol as a conservative, isolated first Release (new
 * architecture: shift/rotate CCR rules are genuinely more complex
 * than any prior mnemonic's own V/C formula), mirroring ADDQ's own
 * R0225 precedent of opening with `.L` size, quick-immediate count,
 * Dn destination only - byte/word and the register-count form are
 * both deliberately deferred to future "second wave" Releases.
 *
 * Encoding: `1110 ccc d ss i tt rrr` - `ccc` (bits 11-9) is the quick
 * shift count (1-8, `0` means `8` - the SAME "quick data" convention
 * ADDQ's own R0225 established), `d` (bit 8) selects direction
 * (`1`=left/ASL, `0`=right/ASR), `ss` (bits 7-6) = `10` fixed (long
 * size, the only size this Release implements), `i` (bit 5) = `0`
 * fixed (quick-immediate count mode; `1` would select the register-
 * count form, out of this Release's own scope), `tt` (bits 4-3) = `00`
 * fixed (Arithmetic Shift; `01`/`10`/`11` select Logical/ROXx/ROx,
 * all out of this Release's own scope), `rrr` (bits 2-0) is the
 * destination register (wildcarded). MATCH holds the quick-count
 * field wildcarded to `0` (the same convention every quick-data
 * MATCH constant in this project uses, e.g. `AM_CPU_OPCODE_
 * ADDQ_L_DN_MATCH`), so the real per-count opcode is built by ORing
 * in `field << 9`. Cross-checked against two well-known real-hardware
 * opcode values with a data field of 1 explicitly ORed in:
 * `ASL.L #1,D0 = (ASL_L_DN_MATCH | (1 << 9)) = 0xE380` and
 * `ASR.L #1,D0 = (ASR_L_DN_MATCH | (1 << 9)) = 0xE280` - both match
 * this derivation exactly.
 * `MASK = 0xF1F8` - the same wildcard shape used throughout this
 * project ("one 3-bit field at bits 11-9, one 3-bit field at bits
 * 2-0, everything else fixed"), re-confirmed rather than assumed for
 * this genuinely different opcode class (`1110`-prefixed, never used
 * before in this project).
 *
 * Since the quick count is always 1-8 (never 0), NEITHER handler
 * needs the "shift count is 0: X unaffected, C cleared" special case
 * the MC68000 reference defines for the general (register-count)
 * form - re-confirmed by direct inspection of Musashi's own
 * `asl/asr,32,s` handlers (the "static"/quick-count form), which have
 * no such branch at all, unlike their own `,32,r` (register-count)
 * counterparts.
 *
 * ASL's own CCR (re-derived from Musashi's own `asl,32,s` handler,
 * not assumed to mirror ADD's own formula): N/Z computed from the
 * result exactly like every arithmetic mnemonic (`set_nz_flags`
 * reused unchanged); `X = C` = the LAST bit shifted out of the top,
 * i.e. bit `(32 - data)` of the ORIGINAL value; `V` is set unless the
 * TOP `(data + 1)` bits of the ORIGINAL value are all identical (all
 * `0` or all `1`) - "the sign bit changed at some point during the
 * shift", re-derived from Musashi's own `m68ki_shift_32_table`-based
 * mask-and-compare idiom, reimplemented here as a direct mask
 * computation (`0xFFFFFFFFu << (32 - (data + 1))`) rather than a
 * lookup table, since `.L` size never hits the width-overflow edge
 * case BYTE size's own static-count form has to special-case (this
 * Release deliberately excludes `.B`, deferring that edge case to a
 * future Release's own Gate 0).
 *
 * ASR's own CCR: V is ALWAYS CLEAR (arithmetic right shift can never
 * overflow, confirmed via Musashi's own `FLAG_V = VFLAG_CLEAR`); `X =
 * C` = bit `(data - 1)` of the ORIGINAL value (the last bit shifted
 * out of the bottom); the result is computed as an explicit,
 * portable sign-extending right shift (`(a >> data) | (sign-extension
 * mask if the original value was negative)`), NOT a raw C signed
 * right-shift operator (implementation-defined behavior avoided,
 * matching this project's own established carefulness elsewhere).
 *
 * No fallible Memory operation: both forms operate purely on
 * registers, `pc += 2`.
 *
 * New mnemonic family, new files: `tests/machine/test_cpu_asl.c` and
 * `tests/machine/test_cpu_asr.c` (matching the "new mnemonic, new
 * file" precedent), new executables (CMakeLists.txt).
 *
 * No new ADR. See releases/R0245_CPU_Shift_Rotate_Asl_Asr_Long/specs/.
 */
#define AM_CPU_OPCODE_ASL_L_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASL_L_DN_MATCH ((uint16_t)0xE180u)
#define AM_CPU_OPCODE_ASR_L_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASR_L_DN_MATCH ((uint16_t)0xE080u)

/*
 * ASL/ASR.W <ea> - Memory addressing forms (Motorola MC68000 Family
 * Programmer's Reference Manual): R0275. The first Shift/Rotate
 * Release with a fallible Memory operand - every prior Shift/Rotate
 * Release (R0245-R0258) explicitly documented "No fallible Memory
 * operation" for its own Dn-destination forms. This is a genuinely
 * DIFFERENT opcode sub-format from the register forms, not an
 * offset-ladder extension of a Dn-only base the way every other
 * memory-form Release in this codebase has been (ADDI/SUBI/ANDI/ORI/
 * EORI R0269-R0273, CMPI R0267, CLR/NOT R0264, TST R0274) - the
 * memory form has NO count field at all (the shift/rotate amount is
 * always exactly 1), is WORD-ONLY (no `.B`/`.L` memory forms exist on
 * real hardware), and repurposes the register form's own 2-bit `ss`
 * (size) field - normally `00`/`01`/`10` for B/W/L - to the otherwise-
 * illegal value `11` as the "this is the memory form" marker:
 *
 *   Register form (R0245-R0258): 1110 ccc d ss i tt rrr
 *   Memory form   (this Release): 1110 0  tt d 11 mmm rrr
 *
 * `tt` (bits 10-9 here, vs. bits 4-3 in the register form - SAME
 * 2-bit type values, DIFFERENT bit position): `00`=AS, `01`=LS,
 * `10`=ROX, `11`=RO. `d` (bit 8, same position as the register form):
 * `1`=left, `0`=right. Bits 7-6 fixed to `11` (the memory-form
 * marker, occupying the register form's own size-field position -
 * never a valid size value there, so no ambiguity is possible). Bits
 * 5-0 are the `<ea>` (mode+register), restricted to the seven
 * memory-alterable forms - Dn is excluded (already has its own
 * separate encoding above) and An-direct/PC-relative/immediate are
 * excluded (illegal shift/rotate targets), the identical exclusion
 * set CLR's/NOT's own R0264 and every subsequent memory-form Release
 * has established.
 *
 * Base MATCH per mnemonic (mode=000 placeholder, not itself reachable
 * - same convention CLR_B_MATCH/NOT_B_MATCH already established):
 * ASR=`0xE0C0`, ASL=`0xE1C0`. Applying the SAME `+0x008`-per-mode
 * offset ladder R0261's own MOVEA first established:
 *
 *   ASR.W (An): MASK 0xFFF8, MATCH 0xE0D0
 *   ASL.W (An): MASK 0xFFF8, MATCH 0xE1D0
 *   (remaining six forms per mnemonic follow the identical ladder:
 *   PI +0x08, PD +0x10, DI +0x18, IX +0x20, AW +0x28 (MASK 0xFFFF),
 *   AL +0x29 (MASK 0xFFFF), relative to the AI form)
 *
 * Cross-checked against Musashi's own opcode-info table (secondary
 * cross-check only, per Manifest Sec 4.3.1's own source-authority
 * ordering): `asr_16_ea`/`asl_16_ea` etc. use base MASK `0xFFC0`,
 * MATCH values matching this derivation exactly.
 *
 * A GENUINE read-modify-write, unlike every prior Shift/Rotate
 * Release: read the destination, shift/rotate it by exactly 1, write
 * the result back to the SAME address - the same read-modify-write
 * idiom every memory-form Release since R0059 has used, now combined
 * with Shift/Rotate's own compute step for the first time.
 *
 * CCR: the `data=1`, 16-bit-width special case of ASL's/ASR's own
 * already-established Dn-only formulas (R0245), re-derived (not
 * assumed) for the fixed count and narrowed width: ASL - N/Z from the
 * result; `X = C` = original bit 15 (the bit shifted out of the top);
 * `V` set iff original bit 15 != original bit 14 (the top 2 bits
 * differ - the `data+1=2`-bit special case of the general "top bits
 * not all identical" rule). ASR - N/Z from the result; `X = C` =
 * original bit 0 (the bit shifted out of the bottom); `V` is ALWAYS
 * CLEAR (arithmetic right shift can never overflow, unchanged from
 * the Dn-only forms' own already-established finding).
 *
 * PC advancement, per form (opcode word + any ea extension width -
 * uniform across mnemonic, since there is no count field or immediate
 * operand whose width could vary, the same uniform-per-form shape
 * TST's own R0274 memory forms established): AI/PI/PD `pc += 2`
 * (opcode word only, no ea extension word); DI/IX/AW `pc += 4`
 * (opcode + one 16-bit ea extension word); AL `pc += 6` (opcode +
 * 32-bit absolute address).
 *
 * No adjacency hazard: the entire `1110`-prefixed top nibble
 * (`0xE000`-`0xEFFF`) is dedicated exclusively to Shift/Rotate on the
 * plain MC68000 (this project's own reference hardware target) - no
 * other mnemonic lives anywhere nearby. Opcodes matching
 * `1110 1?? d 11 mmmrrr` (bit 11 = `1` combined with the memory-form
 * marker) are unassigned/reserved - not a naming collision with
 * anything else, simply not decoded by any row in this table, and
 * would raise Illegal Instruction (vector 4) on real hardware if ever
 * reached (deferred to the eventual exception-architecture Release's
 * own Gate 0, flagged here so it is not silently missed).
 *
 * LSL/LSR, ROL/ROR, and ROXL/ROXR's own memory forms are deliberately
 * NOT batched into this Release, mirroring the exact pairing R0245's
 * own Dn-form precedent already established for ASL+ASR - kept as
 * their own immediately-following Releases, both to preserve a clean
 * single-mechanism-per-release audit trail for this family's own
 * FIRST fallible-memory Release, and because the remaining three
 * pairs can each be derived by transforming this Release's own
 * frozen source once the mechanism itself is proven.
 *
 * New mnemonic's own new destination surface: extends
 * `tests/machine/test_cpu_asl.c` and `tests/machine/test_cpu_asr.c`
 * in place (the existing Dn-only tests already cover these
 * mnemonics; the memory forms are added as their own clearly-
 * separated sections).
 *
 * No new ADR. See releases/R0275_CPU_Shift_Rotate_Asl_Asr_Address/specs/.
 */
#define AM_CPU_OPCODE_ASR_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ASR_W_AI_MATCH ((uint16_t)0xE0D0u)
#define AM_CPU_OPCODE_ASR_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ASR_W_PI_MATCH ((uint16_t)0xE0D8u)
#define AM_CPU_OPCODE_ASR_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ASR_W_PD_MATCH ((uint16_t)0xE0E0u)
#define AM_CPU_OPCODE_ASR_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ASR_W_DI_MATCH ((uint16_t)0xE0E8u)
#define AM_CPU_OPCODE_ASR_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ASR_W_IX_MATCH ((uint16_t)0xE0F0u)
#define AM_CPU_OPCODE_ASR_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ASR_W_AW_MATCH ((uint16_t)0xE0F8u)
#define AM_CPU_OPCODE_ASR_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ASR_W_AL_MATCH ((uint16_t)0xE0F9u)
#define AM_CPU_OPCODE_ASL_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ASL_W_AI_MATCH ((uint16_t)0xE1D0u)
#define AM_CPU_OPCODE_ASL_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ASL_W_PI_MATCH ((uint16_t)0xE1D8u)
#define AM_CPU_OPCODE_ASL_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ASL_W_PD_MATCH ((uint16_t)0xE1E0u)
#define AM_CPU_OPCODE_ASL_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ASL_W_DI_MATCH ((uint16_t)0xE1E8u)
#define AM_CPU_OPCODE_ASL_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ASL_W_IX_MATCH ((uint16_t)0xE1F0u)
#define AM_CPU_OPCODE_ASL_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ASL_W_AW_MATCH ((uint16_t)0xE1F8u)
#define AM_CPU_OPCODE_ASL_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ASL_W_AL_MATCH ((uint16_t)0xE1F9u)

/*
 * LSL/LSR #<data>,Dn (Logical Shift Left/Right, quick-immediate
 * count, Dn destination, `.L` size only) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0246, the natural companion to
 * ASL/ASR (R0245) - same table shape (`tt` = `01` instead of `00`),
 * re-derived directly from Musashi's own `lsl,32,s`/`lsr,32,s`
 * handlers, batched together in one Release mirroring R0245's own
 * ASL+ASR pairing.
 *
 * Encoding: identical to ASL/ASR's own R0245 shape except `tt` (bits
 * 4-3) = `01` (Logical Shift) instead of `00` (Arithmetic Shift).
 * `MATCH` again holds the quick-count field wildcarded to `0`.
 * Cross-checked against two well-known real-hardware opcode values
 * with the quick-count field explicitly ORed in at 1:
 * `LSL.L #1,D0 = (LSL_L_DN_MATCH | (1 << 9)) = 0xE388`,
 * `LSR.L #1,D0 = (LSR_L_DN_MATCH | (1 << 9)) = 0xE288` - both match.
 * `MASK = 0xF1F8`, unchanged from ASL/ASR's own shape.
 *
 * LSL's own CCR is IDENTICAL to ASL's own R0245 formula in every
 * respect EXCEPT `V`, which is ALWAYS CLEAR (re-confirmed via direct
 * inspection of Musashi's own `lsl,32,s` handler: `FLAG_V =
 * VFLAG_CLEAR`, no top-bits-uniform check at all) - `X = C` reuses
 * the exact same "last bit shifted out of the top" bit position ASL
 * uses.
 *
 * LSR's own CCR: `V` is ALWAYS CLEAR (matching ASR's own R0245
 * finding); `X = C` reuses the exact same "last bit shifted out of
 * the bottom" bit position ASR uses; the RESULT is a plain UNSIGNED
 * right shift with ZERO fill (NOT sign-extended, unlike ASR) -
 * `set_nz_flags` is safely reusable unchanged even though Musashi's
 * own handler writes a literal `FLAG_N = NFLAG_CLEAR`: re-confirmed by
 * direct reasoning (not merely assumed to be equivalent) that for any
 * quick count in 1-8, the zero-filled result's own bit 31 is always
 * 0, so `set_nz_flags`'s own N computation from the result value
 * produces the identical N=0 outcome Musashi's own literal constant
 * does.
 *
 * No fallible Memory operation; `pc += 2`.
 *
 * New mnemonic family, new files: `tests/machine/test_cpu_lsl.c` and
 * `tests/machine/test_cpu_lsr.c`, new executables (CMakeLists.txt).
 *
 * No new ADR. See releases/R0246_CPU_Shift_Rotate_Lsl_Lsr_Long/specs/.
 */
#define AM_CPU_OPCODE_LSL_L_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSL_L_DN_MATCH ((uint16_t)0xE188u)
#define AM_CPU_OPCODE_LSR_L_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSR_L_DN_MATCH ((uint16_t)0xE088u)

/*
 * LSL/LSR.W <ea> - Memory addressing forms (Motorola MC68000 Family
 * Programmer's Reference Manual): R0276. Closes the memory-form gap
 * for LSL and LSR the same way R0275 closed it for ASL/ASR - all
 * seven data-alterable forms, word-only, fixed shift count of 1,
 * reusing the identical opcode sub-format R0275's own Gate 0 research
 * derived: `1110 0 tt d 11 mmmrrr`, with `tt=01` (Logical Shift)
 * instead of `00` (Arithmetic Shift) - the SAME two-bit type value
 * the register form's own R0246 comment already established for LSL/
 * LSR, now at bits 10-9 instead of bits 4-3.
 *
 * Base MATCH per mnemonic (mode=000 placeholder): LSR=`0xE2C0`,
 * LSL=`0xE3C0`. Applying the SAME `+0x008`-per-mode offset ladder
 * R0275's own ASL/ASR comment already states in full:
 *
 *   LSR.W (An): MASK 0xFFF8, MATCH 0xE2D0
 *   LSL.W (An): MASK 0xFFF8, MATCH 0xE3D0
 *   (remaining six forms per mnemonic follow the identical ladder)
 *
 * A genuine read-modify-write, reusing the identical mechanism R0275
 * proved for ASL/ASR: read the destination, shift it by exactly 1,
 * write the result back to the SAME address.
 *
 * CCR: the `data=1`, 16-bit-width special case of LSL's/LSR's own
 * already-established Dn-only formulas (R0246), re-derived for the
 * fixed count and narrowed width: LSL - N/Z from the result; `X = C`
 * = original bit 15 (the bit shifted out of the top); `V` is ALWAYS
 * CLEAR (unlike ASL, which computes V from the top two bits - LSL's
 * own Dn-only forms already established this simpler shape at R0246,
 * re-confirmed here rather than assumed from ASL's own memory-form
 * shape). LSR - N/Z from the result; `X = C` = original bit 0 (the
 * bit shifted out of the bottom); `V` is ALWAYS CLEAR; the result is
 * a plain UNSIGNED right shift with ZERO fill (NOT sign-extended,
 * unlike ASR).
 *
 * PC advancement, per form: identical to ASL's/ASR's own R0275 shape
 * (opcode word + any ea extension width, uniform per form).
 *
 * ROL/ROR and ROXL/ROXR's own memory forms are deliberately NOT
 * batched into this Release, mirroring the exact pairing R0247's/
 * R0248's own Dn-form precedent already established - kept as their
 * own immediately-following Releases.
 *
 * New mnemonic's own new destination surface: extends
 * `tests/machine/test_cpu_lsl.c` and `tests/machine/test_cpu_lsr.c`
 * in place, mirroring ASL's/ASR's own R0275 precedent.
 *
 * No new ADR. See releases/R0276_CPU_Shift_Rotate_Lsl_Lsr_Address/specs/.
 */
#define AM_CPU_OPCODE_LSR_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_LSR_W_AI_MATCH ((uint16_t)0xE2D0u)
#define AM_CPU_OPCODE_LSR_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_LSR_W_PI_MATCH ((uint16_t)0xE2D8u)
#define AM_CPU_OPCODE_LSR_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_LSR_W_PD_MATCH ((uint16_t)0xE2E0u)
#define AM_CPU_OPCODE_LSR_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_LSR_W_DI_MATCH ((uint16_t)0xE2E8u)
#define AM_CPU_OPCODE_LSR_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_LSR_W_IX_MATCH ((uint16_t)0xE2F0u)
#define AM_CPU_OPCODE_LSR_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_LSR_W_AW_MATCH ((uint16_t)0xE2F8u)
#define AM_CPU_OPCODE_LSR_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_LSR_W_AL_MATCH ((uint16_t)0xE2F9u)
#define AM_CPU_OPCODE_LSL_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_LSL_W_AI_MATCH ((uint16_t)0xE3D0u)
#define AM_CPU_OPCODE_LSL_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_LSL_W_PI_MATCH ((uint16_t)0xE3D8u)
#define AM_CPU_OPCODE_LSL_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_LSL_W_PD_MATCH ((uint16_t)0xE3E0u)
#define AM_CPU_OPCODE_LSL_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_LSL_W_DI_MATCH ((uint16_t)0xE3E8u)
#define AM_CPU_OPCODE_LSL_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_LSL_W_IX_MATCH ((uint16_t)0xE3F0u)
#define AM_CPU_OPCODE_LSL_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_LSL_W_AW_MATCH ((uint16_t)0xE3F8u)
#define AM_CPU_OPCODE_LSL_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_LSL_W_AL_MATCH ((uint16_t)0xE3F9u)

/*
 * ROL/ROR #<data>,Dn (Rotate Left/Right, quick-immediate count, Dn
 * destination, `.L` size only) (Motorola MC68000 Family Programmer's
 * Reference Manual): R0247, the third Shift/Rotate type opened,
 * reusing ASL/ASR's (R0245) and LSL/LSR's (R0246) own table shape
 * with `tt = 11` (Rotate) instead of `00`/`01`. Re-derived directly
 * from Musashi's own `rol,32,s`/`ror,32,s` handlers.
 *
 * Encoding: identical shape to ASL/ASR/LSL/LSR's own R0245/R0246
 * rows except `tt` (bits 4-3) = `11`. `MATCH` again holds the
 * quick-count field wildcarded to `0`. Cross-checked against two
 * well-known real-hardware opcode values with the quick-count field
 * explicitly ORed in at 1: `ROL.L #1,D0 =
 * (ROL_L_DN_MATCH | (1 << 9)) = 0xE398`,
 * `ROR.L #1,D0 = (ROR_L_DN_MATCH | (1 << 9)) = 0xE298` - both match.
 * `MASK = 0xF1F8`, unchanged.
 *
 * *** GENUINELY NEW: X IS NOT TOUCHED AT ALL BY ROTATE ***, re-
 * confirmed by direct inspection of Musashi's own `rol,32,s`/
 * `ror,32,s` handlers, neither of which assigns `FLAG_X` anywhere -
 * a real difference from every Shift instruction (ASL/ASR/LSL/LSR),
 * all four of which set `X = C` together. Rotation only ever affects
 * `C`, never `X`. The handler therefore must NOT clear `AM_CPU_SR_X`
 * in its own flag-clearing mask, unlike every prior CCR-affecting
 * handler in this project, which always explicitly clears and then
 * conditionally re-sets every flag it touches.
 *
 * `V` is ALWAYS CLEAR for both ROL and ROR (confirmed via Musashi's
 * own `FLAG_V = VFLAG_CLEAR` in both handlers).
 *
 * `C` (re-derived independently for each direction, not assumed to
 * reuse the shift instructions' own formulas merely because the bit-
 * position tricks look similar): ROL's own `C` = bit `(32 - data)` of
 * the ORIGINAL value (the bit rotated out of the top - the SAME
 * position ASL's/LSL's own `C` uses). ROR's own `C` = bit `(data - 1)`
 * of the ORIGINAL value (the bit rotated out of the bottom - the SAME
 * position ASR's/LSR's own `C` uses) - re-confirmed, not assumed,
 * since rotation's own carry could plausibly have differed from a
 * shift's own carry at the same bit position.
 *
 * The rotation itself: `ROL(a, data) = (a << data) | (a >> (32 -
 * data))`; `ROR(a, data) = (a >> data) | (a << (32 - data))` - safe
 * for `data` in `1..8` (never `0` or `32`, avoiding any shift-amount
 * UB).
 *
 * No fallible Memory operation; `pc += 2`.
 *
 * New mnemonic family, new files: `tests/machine/test_cpu_rol.c` and
 * `tests/machine/test_cpu_ror.c`, new executables (CMakeLists.txt).
 *
 * No new ADR. See releases/R0247_CPU_Shift_Rotate_Rol_Ror_Long/specs/.
 */
#define AM_CPU_OPCODE_ROL_L_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROL_L_DN_MATCH ((uint16_t)0xE198u)
#define AM_CPU_OPCODE_ROR_L_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROR_L_DN_MATCH ((uint16_t)0xE098u)

/*
 * ROL/ROR.W <ea> - Memory addressing forms (Motorola MC68000 Family
 * Programmer's Reference Manual): R0277. Closes the memory-form gap
 * for ROL and ROR the same way R0275/R0276 closed it for ASL/ASR and
 * LSL/LSR - all seven data-alterable forms, word-only, fixed rotate
 * count of 1, reusing the identical opcode sub-format R0275's own
 * Gate 0 research derived: `1110 0 tt d 11 mmmrrr`, with `tt=11`
 * (Rotate) instead of `00`/`01` - the SAME two-bit type value the
 * register form's own R0247 comment already established for ROL/ROR,
 * now at bits 10-9 instead of bits 4-3.
 *
 * Base MATCH per mnemonic (mode=000 placeholder): ROR=`0xE6C0`,
 * ROL=`0xE7C0`. Applying the SAME `+0x008`-per-mode offset ladder:
 *
 *   ROR.W (An): MASK 0xFFF8, MATCH 0xE6D0
 *   ROL.W (An): MASK 0xFFF8, MATCH 0xE7D0
 *   (remaining six forms per mnemonic follow the identical ladder)
 *
 * A genuine read-modify-write, reusing the identical mechanism
 * R0275/R0276 proved: read the destination, rotate it by exactly 1,
 * write the result back to the SAME address.
 *
 * CCR: the `data=1`, 16-bit-width special case of ROL's/ROR's own
 * already-established Dn-only formulas (R0247), re-derived for the
 * fixed count and narrowed width: N/Z from the result; `V` is ALWAYS
 * CLEAR; `C` = the bit rotated out (original bit 15 for ROL, original
 * bit 0 for ROR) - `X` is DELIBERATELY LEFT ENTIRELY UNTOUCHED (not
 * even cleared), the SAME genuinely-new-relative-to-Shift finding
 * ROL's/ROR's own R0247 comment already established: rotate
 * instructions never touch X at all, unlike every Shift instruction
 * (ASL/ASR/LSL/LSR), which all set X = C together.
 *
 * PC advancement, per form: identical to ASL's/ASR's/LSL's/LSR's own
 * R0275/R0276 shape (opcode word + any ea extension width, uniform
 * per form).
 *
 * ROXL/ROXR's own memory forms are deliberately NOT batched into this
 * Release, mirroring the exact pairing R0248's own Dn-form precedent
 * already established - kept as its own immediately-following
 * Release, since ROXL's/ROXR's own X-consumed-as-an-input mechanic
 * has no memory-form precedent yet and deserves its own careful
 * re-derivation rather than a blind transformation from this
 * Release's own frozen source.
 *
 * New mnemonic's own new destination surface: extends
 * `tests/machine/test_cpu_rol.c` and `tests/machine/test_cpu_ror.c`
 * in place, mirroring ASL's/ASR's own R0275 and LSL's/LSR's own R0276
 * precedent.
 *
 * No new ADR. See releases/R0277_CPU_Shift_Rotate_Rol_Ror_Address/specs/.
 */
#define AM_CPU_OPCODE_ROR_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROR_W_AI_MATCH ((uint16_t)0xE6D0u)
#define AM_CPU_OPCODE_ROR_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROR_W_PI_MATCH ((uint16_t)0xE6D8u)
#define AM_CPU_OPCODE_ROR_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROR_W_PD_MATCH ((uint16_t)0xE6E0u)
#define AM_CPU_OPCODE_ROR_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROR_W_DI_MATCH ((uint16_t)0xE6E8u)
#define AM_CPU_OPCODE_ROR_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROR_W_IX_MATCH ((uint16_t)0xE6F0u)
#define AM_CPU_OPCODE_ROR_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ROR_W_AW_MATCH ((uint16_t)0xE6F8u)
#define AM_CPU_OPCODE_ROR_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ROR_W_AL_MATCH ((uint16_t)0xE6F9u)
#define AM_CPU_OPCODE_ROL_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROL_W_AI_MATCH ((uint16_t)0xE7D0u)
#define AM_CPU_OPCODE_ROL_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROL_W_PI_MATCH ((uint16_t)0xE7D8u)
#define AM_CPU_OPCODE_ROL_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROL_W_PD_MATCH ((uint16_t)0xE7E0u)
#define AM_CPU_OPCODE_ROL_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROL_W_DI_MATCH ((uint16_t)0xE7E8u)
#define AM_CPU_OPCODE_ROL_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROL_W_IX_MATCH ((uint16_t)0xE7F0u)
#define AM_CPU_OPCODE_ROL_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ROL_W_AW_MATCH ((uint16_t)0xE7F8u)
#define AM_CPU_OPCODE_ROL_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ROL_W_AL_MATCH ((uint16_t)0xE7F9u)

/*
 * ROXL/ROXR #<data>,Dn (Rotate Left/Right through Extend,
 * quick-immediate count, Dn destination, `.L` size only) (Motorola
 * MC68000 Family Programmer's Reference Manual): R0248, the FOURTH
 * and final Shift/Rotate type at this scope level, reusing
 * ASL/ASR/LSL/LSR/ROL/ROR's own table shape with `tt = 10`. Scoped
 * per the CPU Architecture Release Optimization Protocol as its own
 * isolated Release despite reusing the family's own table shape,
 * since ROX genuinely introduces new architecture within the family:
 * unlike ROL/ROR (R0247), the X flag participates IN the rotation
 * itself, both as an INPUT (the existing X value rotates into the
 * register) and an OUTPUT (the bit rotated out becomes the new X).
 *
 * Encoding: identical shape to the other five Shift/Rotate rows
 * except `tt` (bits 4-3) = `10`. `MATCH` again holds the quick-count
 * field wildcarded to `0`. Cross-checked against the well-known
 * real-hardware opcode value `ROXL.L #1,D0 =
 * (ROXL_L_DN_MATCH | (1 << 9)) = 0xE390` (already used as an
 * out-of-scope cross-check at R0247 to confirm the `tt` field
 * ordering); `ROXR.L #1,D0 = (ROXR_L_DN_MATCH | (1 << 9)) = 0xE290`
 * follows the same derivation pattern. `MASK = 0xF1F8`, unchanged.
 *
 * The rotation is conceptually a rotation of a 33-BIT quantity (the
 * 32-bit register value plus the X flag as an extra bit), re-derived
 * directly from Musashi's own `roxl,32,s`/`roxr,32,s` handlers (the
 * non-64-bit fallback branch specifically, which expresses the
 * operation as explicit bit masks rather than a 64-bit rotate
 * primitive) and independently cross-checked by hand-simulating the
 * single-bit-rotate-through-X operation repeated `data` times for
 * `data` = 1 and 2, confirming both the resulting value's own bit
 * layout and Musashi's own `new_x_flag` formula match at each step.
 *
 * ROXL: `new_x = bit(32 - data)` of the ORIGINAL value (the bit
 * rotated out of the top - the SAME position ROL's own `C` uses).
 * The result's own top `(32 - data)` bits come from the ORIGINAL
 * value shifted left by `data` (`a << data`); the bottom `data` bits
 * are built from the OLD X flag (as the most-significant bit of that
 * group) followed by the original value's own top `(data - 1)` bits
 * (extracted via `(a >> (32 - data)) >> 1` - deliberately split into
 * two shifts of at most 31 each to avoid the `a >> 32` undefined-
 * behavior a single combined shift would hit at `data = 1`).
 *
 * ROXR: `new_x = bit(data - 1)` of the ORIGINAL value (the bit
 * rotated out of the bottom - the SAME position ROR's own `C` uses).
 * The result's own bottom `(32 - data)` bits come from the ORIGINAL
 * value shifted right by `data`; the top `data` bits are built from
 * the original value's own bottom `(data - 1)` bits followed by the
 * OLD X flag (as the least-significant bit of that group).
 *
 * *** GENUINELY NEW: `C` AND `X` ARE SET TO THE SAME NEW VALUE ***
 * (re-confirmed via Musashi's own `FLAG_C = FLAG_X = ...` assignment
 * in both handlers) - a THIRD distinct CCR relationship for this
 * project's own Shift/Rotate family, alongside the shift instructions'
 * own "X = C, both newly computed" (R0245/R0246) and Rotate's own "X
 * untouched, only C newly computed" (R0247). Here, both `X` and `C`
 * are newly computed AND equal to each other, but - unlike ASL/ASR/
 * LSL/LSR - the OLD `X` value is also consumed as an INPUT to the
 * rotation itself, not merely overwritten.
 *
 * `V` is ALWAYS CLEAR for both (confirmed via Musashi's own
 * `FLAG_V = VFLAG_CLEAR` in both handlers).
 *
 * No fallible Memory operation; `pc += 2`.
 *
 * New mnemonic family, new files: `tests/machine/test_cpu_roxl.c` and
 * `tests/machine/test_cpu_roxr.c`, new executables (CMakeLists.txt).
 *
 * No new ADR. See releases/R0248_CPU_Shift_Rotate_Roxl_Roxr_Long/specs/.
 */
#define AM_CPU_OPCODE_ROXL_L_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXL_L_DN_MATCH ((uint16_t)0xE190u)
#define AM_CPU_OPCODE_ROXR_L_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXR_L_DN_MATCH ((uint16_t)0xE090u)

/*
 * ROXL/ROXR.W <ea> - Memory addressing forms (Motorola MC68000 Family
 * Programmer's Reference Manual): R0278. Closes the memory-form gap
 * for ROXL and ROXR the same way R0275/R0276/R0277 closed it for
 * ASL/ASR, LSL/LSR, and ROL/ROR - all seven data-alterable forms,
 * word-only, fixed rotate count of 1. **This Release closes the
 * ENTIRE eight-mnemonic Shift/Rotate memory-form effort** first
 * opened at R0275. Reuses the identical opcode sub-format R0275's own
 * Gate 0 research derived: `1110 0 tt d 11 mmmrrr`, with `tt=10`
 * (Rotate through Extend) - the SAME two-bit type value the register
 * form's own R0248 comment already established for ROXL/ROXR, now at
 * bits 10-9 instead of bits 4-3.
 *
 * Base MATCH per mnemonic (mode=000 placeholder): ROXR=`0xE4C0`,
 * ROXL=`0xE5C0`. Applying the SAME `+0x008`-per-mode offset ladder:
 *
 *   ROXR.W (An): MASK 0xFFF8, MATCH 0xE4D0
 *   ROXL.W (An): MASK 0xFFF8, MATCH 0xE5D0
 *   (remaining six forms per mnemonic follow the identical ladder)
 *
 * A genuine read-modify-write, reusing the identical mechanism
 * R0275/R0276/R0277 proved: read the destination, rotate it through
 * extend by exactly 1, write the result back to the SAME address.
 *
 * The compute step: a THIRD genuinely distinct CCR relationship
 * within this family, re-derived (not assumed) for the `data=1`,
 * 16-bit-width special case of ROXL's/ROXR's own already-established
 * Dn-only formulas (R0248) - X is neither ignored (ROL/ROR, R0277)
 * nor merely mirrored as an output (ASL/ASR/LSL/LSR, R0275/R0276),
 * but actively CONSUMED as an INPUT to the rotate itself: `result_
 * ROXL = ((value << 1) | old_X) & 0xFFFF` (the OLD X value becomes
 * the new LSB); `result_ROXR = ((value >> 1) | (old_X << 15)) &
 * 0xFFFF` (the OLD X value becomes the new MSB). `C` = the bit
 * rotated OUT (original bit 15 for ROXL, original bit 0 for ROXR) -
 * `X = C` afterward, the SAME "X mirrors C" relationship the Shift
 * family (not the plain-Rotate family) uses, but with old X ALSO
 * consumed as an input this time, not merely overwritten as an
 * output. `V` is ALWAYS CLEAR.
 *
 * PC advancement, per form: identical to every prior Shift/Rotate
 * memory-form Release's own shape (opcode word + any ea extension
 * width, uniform per form).
 *
 * With this Release, ASL, ASR, LSL, LSR, ROL, ROR, ROXL, and ROXR all
 * now have complete addressing-mode parity between their own Dn-only
 * and seven-form memory-destination shapes - the eight-mnemonic
 * family initiated at R0275 is closed.
 *
 * New mnemonic's own new destination surface: extends
 * `tests/machine/test_cpu_roxl.c` and `tests/machine/test_cpu_roxr.c`
 * in place, mirroring every prior Shift/Rotate memory-form Release's
 * own precedent.
 *
 * No new ADR. See releases/R0278_CPU_Shift_Rotate_Roxl_Roxr_Address/specs/.
 */
#define AM_CPU_OPCODE_ROXR_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROXR_W_AI_MATCH ((uint16_t)0xE4D0u)
#define AM_CPU_OPCODE_ROXR_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROXR_W_PI_MATCH ((uint16_t)0xE4D8u)
#define AM_CPU_OPCODE_ROXR_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROXR_W_PD_MATCH ((uint16_t)0xE4E0u)
#define AM_CPU_OPCODE_ROXR_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROXR_W_DI_MATCH ((uint16_t)0xE4E8u)
#define AM_CPU_OPCODE_ROXR_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROXR_W_IX_MATCH ((uint16_t)0xE4F0u)
#define AM_CPU_OPCODE_ROXR_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ROXR_W_AW_MATCH ((uint16_t)0xE4F8u)
#define AM_CPU_OPCODE_ROXR_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ROXR_W_AL_MATCH ((uint16_t)0xE4F9u)
#define AM_CPU_OPCODE_ROXL_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROXL_W_AI_MATCH ((uint16_t)0xE5D0u)
#define AM_CPU_OPCODE_ROXL_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROXL_W_PI_MATCH ((uint16_t)0xE5D8u)
#define AM_CPU_OPCODE_ROXL_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROXL_W_PD_MATCH ((uint16_t)0xE5E0u)
#define AM_CPU_OPCODE_ROXL_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROXL_W_DI_MATCH ((uint16_t)0xE5E8u)
#define AM_CPU_OPCODE_ROXL_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ROXL_W_IX_MATCH ((uint16_t)0xE5F0u)
#define AM_CPU_OPCODE_ROXL_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ROXL_W_AW_MATCH ((uint16_t)0xE5F8u)
#define AM_CPU_OPCODE_ROXL_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ROXL_W_AL_MATCH ((uint16_t)0xE5F9u)

/*
 * ASL/ASR Dx,Dy (Arithmetic Shift Left/Right, REGISTER-count, Dn
 * destination, `.L` size only) (Motorola MC68000 Family Programmer's
 * Reference Manual): R0249 opens the register-count Shift/Rotate
 * form - the count comes from a Dn register's own low 6 bits
 * (`Dx & 0x3F`, range 0-63) instead of a fixed 1-8 quick immediate.
 * Same `1110 ccc d ss i tt rrr` table shape the entire quick-count
 * family (R0245-R0248) reused, except bit 5 (`i`) is now `1`
 * (register count) instead of `0` (quick count); `ccc` (bits 11-9) is
 * now the SOURCE register holding the count, not a data field.
 * `MASK = 0xF1F8` unchanged. `MATCH` is each mnemonic's own quick-form
 * MATCH with bit 5 set: `AM_CPU_OPCODE_ASL_L_DN_R_MATCH =
 * (AM_CPU_OPCODE_ASL_L_DN_MATCH | 0x0020) = 0xE1A0`,
 * `AM_CPU_OPCODE_ASR_L_DN_R_MATCH = (AM_CPU_OPCODE_ASR_L_DN_MATCH |
 * 0x0020) = 0xE0A0`. Cross-checked against a well-known real-hardware
 * opcode value with the count register explicitly ORed in:
 * `ASL.L D1,D0 = (0xE1A0 | (1 << 9)) = 0xE3A0`.
 *
 * GENUINELY NEW ARCHITECTURE relative to the quick-count family
 * (R0245's own precedent of scoping conservatively when new CCR
 * shapes appear applies here too - this Release deliberately covers
 * ONLY ASL/ASR, not the remaining six register-count mnemonics):
 * re-derived directly from Musashi's own `asl,32,r`/`asr,32,r`
 * reference handlers, which branch three ways on the count instead of
 * the quick-count form's single unconditional path:
 *
 * 1. `count == 0` (impossible for the quick-count form, whose field is
 *    always 1-8): the destination register is left COMPLETELY
 *    UNCHANGED, `C` is CLEARED, but `X` IS NOT TOUCHED AT ALL - the
 *    only case in this entire Shift/Rotate family where a Shift
 *    instruction (which normally always sets `X = C` together)
 *    leaves `X` alone. `N`/`Z` are still freshly computed from the
 *    (unchanged) value, and `V` is unconditionally cleared.
 * 2. `1 <= count < 32`: reuses the quick-count form's own proven
 *    result/`C`/`X`/`V` formulas unchanged (`C = X` = the bit shifted
 *    out; ASL's own `V` = "top `(count+1)` bits of the original value
 *    are not all identical"; ASR's own `V` always clear; ASR's own
 *    result via explicit sign-extension, not a raw C signed
 *    right-shift).
 * 3. `count >= 32` (a genuinely new range the quick-count form's own
 *    1-8 field can never reach): the result COLLAPSES to a fixed
 *    value - `0` for ASL, and for ASR either `0` (original value
 *    non-negative) or `0xFFFFFFFF` (original value negative, i.e. the
 *    sign bit propagates all the way through). `C`/`X` become a
 *    single-bit test on the ORIGINAL value (ASL's own: `count == 32 ?
 *    bit 0 of the original value : 0`; ASR's own: the original value's
 *    own sign bit, both directions). ASL's own `V` collapses to a
 *    simple `original value != 0` test (no longer the multi-bit "top
 *    N bits identical" comparison, since every original bit has now
 *    been shifted out); ASR's own `V` remains always clear.
 *
 * Both formulas independently verified via a standalone 1152-case
 * numeric cross-check (all 64 possible `count` values 0-63, times 9
 * representative 32-bit operand patterns, times both directions)
 * against an independently-coded bit-by-bit reference implementation
 * (a literal one-bit-at-a-time shift loop, not the same closed-form
 * arithmetic being verified) - zero mismatches, performed BEFORE any
 * handler code was written.
 *
 * Register-field roles are REVERSED relative to the quick-count form:
 * bits 11-9 select the SOURCE register holding the count (`DX` in
 * Musashi's own naming), while bits 2-0 remain the destination
 * register being shifted (`DY`) - both are ordinary register-field
 * reads, no new addressing-mode mechanism. When the SAME register
 * is used for both roles (e.g. `ASL.L D3,D3`), the count must be read
 * from the register's OWN value BEFORE that register is overwritten
 * with the shift result - the same "read all inputs before writing
 * any output" discipline already established by other same-register
 * cases in this project (e.g. AND's/OR's own same-register "value
 * no-op" tests).
 *
 * No fallible Memory operation: both forms operate purely on
 * registers, `pc += 2`.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for `0xE1A0`/`0xE0A0` and
 * every already-ORed-in real opcode value used in this Release's own
 * tests. Found ZERO existing constants or handlers in this range.
 *
 * `tests/machine/test_cpu_asl.c` and `test_cpu_asr.c` are EXTENDED IN
 * PLACE (not forked) - same mnemonic, same file, matching the
 * project's own "one file per mnemonic, extended across releases"
 * convention already established by, e.g., `test_cpu_and.c` across
 * R0016/R0019.
 *
 * No new ADR. See releases/R0249_CPU_Shift_Rotate_Asl_Asr_Register/specs/.
 */
#define AM_CPU_OPCODE_ASL_L_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASL_L_DN_R_MATCH ((uint16_t)0xE1A0u)
#define AM_CPU_OPCODE_ASR_L_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASR_L_DN_R_MATCH ((uint16_t)0xE0A0u)

/*
 * LSL/LSR Dx,Dy (Logical Shift Left/Right, REGISTER-count, Dn
 * destination, `.L` size only) (Motorola MC68000 Family Programmer's
 * Reference Manual): R0250, the natural companion to ASL/ASR's own
 * R0249 register-count form, reusing the exact same table shape
 * (`tt = 01` instead of `00`) and re-derived directly from Musashi's
 * own `lsl,32,r`/`lsr,32,r` reference handlers - NOT assumed to
 * mirror ASL/ASR merely because the opcode shape and the
 * `1 <= count < 32` formula happen to be identical.
 *
 * `AM_CPU_OPCODE_LSL_L_DN_R_MATCH = (AM_CPU_OPCODE_LSL_L_DN_MATCH |
 * 0x0020) = 0xE1A8`, `AM_CPU_OPCODE_LSR_L_DN_R_MATCH =
 * (AM_CPU_OPCODE_LSR_L_DN_MATCH | 0x0020) = 0xE0A8`. `MASK = 0xF1F8`
 * unchanged.
 *
 * Confirmed by direct comparison against ASL's/ASR's own R0249
 * formulas: the SAME three-way branch shape applies (`count == 0`:
 * destination unchanged, `C` cleared, `X` untouched; `1 <= count <
 * 32`: the quick-count form's own proven formula; `count >= 32`:
 * result collapses to `0`, with `C`/`X` reading a single bit of the
 * ORIGINAL value only when `count == 32` EXACTLY, clearing
 * unconditionally for any larger count - matching ASL's own R0249
 * shape, not ASR's own sign-dependent shape, since LSR's own zero-fill
 * result has no "sign" to depend on). The ONE genuine difference from
 * ASL/ASR: **`V` is ALWAYS CLEAR in every branch for both LSL and
 * LSR** (confirmed via Musashi's own `FLAG_V = VFLAG_CLEAR`
 * unconditionally in both handlers - LSL never gets ASL's own
 * "top bits identical" check at all). **LSR's own result is a plain
 * UNSIGNED right shift with ZERO fill at every count 1-31, making `N`
 * ALWAYS CLEAR** for any nonzero count below 32 (re-confirmed via
 * Musashi's own unconditional `FLAG_N = NFLAG_CLEAR` in that branch,
 * extending LSR's own quick-count R0246 finding to the full 1-31
 * range, not just 1-8).
 *
 * Both formulas independently verified via the same standalone
 * 1152-case numeric cross-check methodology R0249 established (all 64
 * possible `count` values, 9 representative 32-bit operand patterns,
 * both directions) against an independently-coded bit-by-bit reference
 * implementation - zero mismatches, performed BEFORE any handler code
 * was written.
 *
 * Register-field roles, same-register handling, and the "read all
 * inputs before writing any output" discipline are all identical to
 * ASL's/ASR's own R0249 shape - no new mechanism beyond the CCR
 * formula re-derivation itself.
 *
 * No fallible Memory operation: both forms operate purely on
 * registers, `pc += 2`.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for `0xE1A8`/`0xE0A8`. Found
 * ZERO existing constants or handlers in this range.
 *
 * `tests/machine/test_cpu_lsl.c` and `test_cpu_lsr.c` are EXTENDED IN
 * PLACE (not forked), matching R0249's own extension convention.
 *
 * No new ADR. See releases/R0250_CPU_Shift_Rotate_Lsl_Lsr_Register/specs/.
 */
#define AM_CPU_OPCODE_LSL_L_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSL_L_DN_R_MATCH ((uint16_t)0xE1A8u)
#define AM_CPU_OPCODE_LSR_L_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSR_L_DN_R_MATCH ((uint16_t)0xE0A8u)

/*
 * ROL/ROR Dx,Dy (Rotate Left/Right, REGISTER-count, Dn destination,
 * `.L` size only) (Motorola MC68000 Family Programmer's Reference
 * Manual): R0251, its own dedicated Release (deliberately NOT batched
 * with LSL's/LSR's own R0250 release, which had already discovered
 * during its own Gate 0 that ROL/ROR use a GENUINELY DIFFERENT branch
 * shape from the three-way ASL/ASR/LSL/LSR pattern). Reuses the same
 * table shape with `tt = 11` (Rotate) instead of `00`/`01`.
 *
 * `AM_CPU_OPCODE_ROL_L_DN_R_MATCH = (AM_CPU_OPCODE_ROL_L_DN_MATCH |
 * 0x0020) = 0xE1B8`, `AM_CPU_OPCODE_ROR_L_DN_R_MATCH =
 * (AM_CPU_OPCODE_ROR_L_DN_MATCH | 0x0020) = 0xE0B8`. `MASK = 0xF1F8`
 * unchanged.
 *
 * GENUINELY DIFFERENT ARCHITECTURE relative to ASL/ASR/LSL/LSR's own
 * register-count form, re-derived directly from Musashi's own
 * `rol,32,r`/`ror,32,r` reference handlers:
 *
 * - Only a TWO-way branch exists, not three: `orig_shift == 0` (a
 *   true no-op - the destination is left COMPLETELY UNCHANGED, `C`
 *   CLEARED) vs. `orig_shift != 0` (rotation occurs). There is no
 *   separate `count >= 32` collapse branch at all - Rotate's own
 *   periodicity makes any count a full multiple of 32 behave
 *   identically in VALUE to a rotation by its own remainder, so the
 *   rotation amount is simply reduced modulo 32
 *   (`effective_shift = orig_shift & 31`) before rotating.
 * - A subtle THIRD state hides inside "`orig_shift != 0`": when
 *   `orig_shift == 32` EXACTLY, `effective_shift` reduces to `0`
 *   (a value no-op, matching a true `orig_shift == 0` no-op's own
 *   RESULT), but this is NOT the same case as `orig_shift == 0` -
 *   `C` is FRESHLY RECOMPUTED from a full-rotation formula here
 *   (reading a single bit of the ORIGINAL value - bit 0 for ROL, bit
 *   31 for ROR - the bit that would be the "last one rotated out" of
 *   a complete 32-step rotation), rather than being unconditionally
 *   cleared the way the true `orig_shift == 0` no-op clears it. Two
 *   inputs that produce the IDENTICAL destination value can therefore
 *   produce DIFFERENT `C` outcomes, purely because one arrived via
 *   `orig_shift == 0` and the other via `orig_shift == 32`.
 * - `X` is NOT TOUCHED AT ALL, in either branch - re-confirmed by
 *   direct inspection of Musashi's own handlers (neither assigns
 *   `FLAG_X` anywhere), matching ROL's/ROR's own quick-count R0247
 *   finding, extended to the register-count form.
 * - `V` is ALWAYS CLEAR in both branches.
 *
 * Unified closed-form formulas (avoiding the `orig_shift == 0` vs.
 * `orig_shift == 32` special-case split at the RESULT level, since
 * both leave the value a no-op; only `C` needs the distinct
 * treatment): `effective_shift = orig_shift & 0x1F`; if
 * `effective_shift == 0` (which happens for `orig_shift` in `{0, 32}`
 * within the 0-63 range this handler ever sees), the result is the
 * unchanged value and `C` is computed from a single bit of the
 * ORIGINAL value (ROL: bit 0; ROR: bit 31) - but ONLY when
 * `orig_shift != 0` in the first place; the `orig_shift == 0` case is
 * handled as its own distinct early return that clears `C`
 * unconditionally instead.
 *
 * Independently verified via a standalone 1152-case numeric
 * cross-check BEFORE any handler code was written: the closed-form
 * formulas above compared against an independently-coded reference
 * that performs a LITERAL one-bit-at-a-time rotation `orig_shift`
 * times (i.e. NOT pre-reducing the count modulo 32 in the reference
 * implementation itself), positively confirming the periodicity
 * assumption the closed-form formula depends on, not merely assuming
 * it. Zero mismatches across all 64 possible `orig_shift` values, 9
 * representative 32-bit operand patterns, and both directions.
 *
 * Register-field roles, same-register handling, and the "read all
 * inputs before writing any output" discipline are identical to
 * ASL's/ASR's/LSL's/LSR's own register-count shape.
 *
 * No fallible Memory operation: both forms operate purely on
 * registers, `pc += 2`.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for `0xE1B8`/`0xE0B8`. Found
 * ZERO existing constants or handlers in this range.
 *
 * `tests/machine/test_cpu_rol.c` and `test_cpu_ror.c` are EXTENDED IN
 * PLACE (not forked), matching R0249's/R0250's own extension
 * convention.
 *
 * No new ADR. See releases/R0251_CPU_Shift_Rotate_Rol_Ror_Register/specs/.
 */
#define AM_CPU_OPCODE_ROL_L_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROL_L_DN_R_MATCH ((uint16_t)0xE1B8u)
#define AM_CPU_OPCODE_ROR_L_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROR_L_DN_R_MATCH ((uint16_t)0xE0B8u)

/*
 * ROXL/ROXR Dx,Dy (Rotate through Extend Left/Right, REGISTER-count,
 * Dn destination, `.L` size only) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0252, the LAST remaining
 * register-count Shift/Rotate mnemonic pair, completing the ENTIRE
 * register-count Shift/Rotate family. Reuses the same table shape
 * with `tt = 10` (Rotate through Extend) instead of `00`/`01`/`11`.
 *
 * `AM_CPU_OPCODE_ROXL_L_DN_R_MATCH = (AM_CPU_OPCODE_ROXL_L_DN_MATCH |
 * 0x0020) = 0xE1B0`, `AM_CPU_OPCODE_ROXR_L_DN_R_MATCH =
 * (AM_CPU_OPCODE_ROXR_L_DN_MATCH | 0x0020) = 0xE0B0`. `MASK = 0xF1F8`
 * unchanged.
 *
 * GENUINELY DIFFERENT ARCHITECTURE from BOTH prior register-count
 * shapes, re-derived directly from Musashi's own `roxl,32,r`/
 * `roxr,32,r` reference handlers (non-64-bit fallback branch, for a
 * clearer bit-by-bit derivation):
 *
 * - The rotation is 33-BIT (32 data bits plus X, matching ROXL's/
 *   ROXR's own quick-count R0248 finding), so its own PERIOD is 33,
 *   not 32. The effective rotation amount is therefore
 *   `effective_shift = orig_shift % 33` (modulo 33, NOT `& 0x1F`/mod
 *   32 the way ROL/ROR's own register-count form reduces).
 * - Only ONE no-op condition exists, not two divergent ones the way
 *   ROL/ROR exhibited: `effective_shift == 0` - which happens for
 *   BOTH `orig_shift == 0` (the field's own natural zero) AND
 *   `orig_shift == 33` (the only other multiple of 33 reachable
 *   within the 0-63 range `Dx & 0x3F` produces) - leaves the
 *   destination COMPLETELY UNCHANGED. UNLIKE ROL/ROR, where
 *   `orig_shift == 0` and `orig_shift == 32` diverged in `C`, ROXL's/
 *   ROXR's own two zero-equivalent inputs behave IDENTICALLY: `C` is
 *   set to whatever `X` CURRENTLY holds (not cleared, and not
 *   recomputed from a bit of the operand) - X's own persistent state
 *   is what a true 33-bit rotation by a multiple of 33 preserves.
 * - For `effective_shift` in `1..32`, the SAME "old X rotates in as
 *   an input, new C/X are set together from the bit rotated out"
 *   mechanic ROXL's/ROXR's own quick-count R0248 established applies
 *   unchanged, generalized from a fixed `data` of 1-8 to any
 *   `effective_shift` of 1-32 - independently verified via a
 *   standalone 1152-case numeric cross-check (shift values 1 through
 *   32, not just 1 through 8) against an iterative single-bit
 *   reference implementation, zero mismatches, performed BEFORE any
 *   handler code was written.
 * - `V` is ALWAYS CLEAR in every branch.
 *
 * No fallible Memory operation: both forms operate purely on
 * registers, `pc += 2`.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for `0xE1B0`/`0xE0B0`. Found
 * ZERO existing constants or handlers in this range.
 *
 * `tests/machine/test_cpu_roxl.c` and `test_cpu_roxr.c` are EXTENDED
 * IN PLACE (not forked), matching R0249's/R0250's/R0251's own
 * extension convention.
 *
 * No new ADR. See releases/R0252_CPU_Shift_Rotate_Roxl_Roxr_Register/specs/.
 */
#define AM_CPU_OPCODE_ROXL_L_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXL_L_DN_R_MATCH ((uint16_t)0xE1B0u)
#define AM_CPU_OPCODE_ROXR_L_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXR_L_DN_R_MATCH ((uint16_t)0xE0B0u)

/*
 * ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR .B/.W #<data>,Dn handlers
 * (Motorola MC68000 Family Programmer's Reference Manual): R0258, the
 * Shift/Rotate family's own byte/word "second wave" for the
 * quick-count form (register-count byte/word deferred to a follow-up
 * Release, mirroring how quick-count and register-count were
 * themselves always separate Releases throughout this family).
 *
 * Pure size-field substitution - the same axis-fill pattern already
 * used repeatedly for MOVE/ADD/SUB/CMP/AND/OR/EOR/ADDQ/SUBQ's own
 * byte/word "second wave" Releases. The shift/rotate opcode word's
 * own `ss` field (bits 7-6) already encodes size (`00` = byte, `01` =
 * word, `10` = long) in EVERY `.L` MATCH constant already frozen
 * above - substituting `00`/`01` for `10` gives each new MATCH
 * directly: `.B` = `.L` MATCH `- 0x80`, `.W` = `.L` MATCH `- 0x40`.
 * `MASK = 0xF1F8` unchanged (only the count/register field, bits
 * 11-9, is wildcarded - identical to every `.L` quick-count MASK
 * already established at R0245-R0248). Every one of the eight
 * mnemonics' own CCR shape was already individually derived and
 * proven at `.L` quick-count (R0245-R0248) - this Release introduces
 * no new CCR derivation, only a width substitution.
 *
 * GENUINE NEW EDGE CASE FOUND AND RESOLVED: unlike `.L` (width 32,
 * quick-count data always 1-8, always far below the width) and `.W`
 * (width 16, same headroom), `.B`'s own width (8) exactly equals
 * quick-count's own maximum data value (8, encoded by field 0 per the
 * project's own established "field=0 means 8" convention). ASL.B's
 * own V-flag formula - `top_bits_mask = mask << (width - (data + 1))`
 * - hits `width - (data + 1) = 8 - 9 = -1` at this exact boundary: an
 * undefined negative shift in C, not merely a wrong answer. Confirmed
 * against Musashi's own `asl,8,s,.` handler BEFORE writing any code:
 * its own V-flag line carries an explicit `&& shift < 8` guard found
 * in NO other size's own ASL handler (`,16,s,.`/`,32,s,.` have no such
 * guard, because their own widths always exceed quick-count's own
 * max data) - confirming this is a real, size-specific hardware
 * boundary, not an implementation artifact. `handle_asl_b_dn`
 * therefore branches: for `data < 8`, the general top-bits-mask
 * formula (unchanged in shape from `.L`/`.W`); for `data == 8`
 * (reachable only here), overflow is set whenever the ORIGINAL value
 * is nonzero at all - matching Musashi's own bypassed comparison
 * exactly. Numerically pre-verified across all eight mnemonics, both
 * widths, count 1-8, nine representative operand patterns, and both
 * `X`-starting-states (2304 cases) against an independent bit-by-bit
 * "long way" reference before writing any handler code; this ASL.B
 * boundary was the only mismatch found, and only after the reference
 * itself was corrected first (an off-by-one in the reference's own
 * V-flag check, not the closed-form formula).
 *
 * Every other mnemonic's own quick-count formula (ASR/LSL/LSR's own
 * carry-out bit position; ROL/ROR's own wrap-around; ROXL/ROXR's own
 * X-rotation) generalizes to `.B`/`.W` by pure width substitution -
 * `32u` replaced by `8u`/`16u`, `0xFFFFFFFFu` replaced by
 * `0xFFu`/`0xFFFFu` - with the narrow-width result merged back into
 * the destination register's own unaffected upper bits, exactly the
 * "two-sided partial-width idiom" already used identically at every
 * prior byte/word Release (MOVE.B/W R0009; ADD.B/W R0013; SUB.B/W
 * R0014; ADDQ.B/W R0230-ish; SUBQ.B/W similarly). ROL/ROR's own `X`
 * untouched, V/C-clear-then-conditionally-set convention carries over
 * unchanged; ROXL/ROXR's own 33-bit-period mechanic does NOT apply
 * here (that was specific to the REGISTER-count form's own count
 * range 0-63 - quick-count's own range 1-8 never approaches a
 * rotate-through-X period boundary at either width).
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all sixteen of this
 * Release's own new MATCH values (`0xE100`/`0xE140`/`0xE000`/`0xE040`/
 * `0xE108`/`0xE148`/`0xE008`/`0xE048`/`0xE118`/`0xE158`/`0xE018`/
 * `0xE058`/`0xE110`/`0xE150`/`0xE010`/`0xE050`). Found ZERO existing
 * constants or handlers in this range.
 *
 * `tests/machine/test_cpu_asl.c`/`test_cpu_asr.c`/`test_cpu_lsl.c`/
 * `test_cpu_lsr.c`/`test_cpu_rol.c`/`test_cpu_ror.c`/
 * `test_cpu_roxl.c`/`test_cpu_roxr.c` are all EXTENDED IN PLACE (not
 * forked), matching every prior Shift/Rotate Release's own extension
 * convention.
 *
 * No new ADR. See releases/R0258_CPU_Shift_Rotate_Quick_Byte_Word/specs/.
 */
#define AM_CPU_OPCODE_ASL_B_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASL_B_DN_MATCH  ((uint16_t)0xE100u)
#define AM_CPU_OPCODE_ASL_W_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASL_W_DN_MATCH  ((uint16_t)0xE140u)
#define AM_CPU_OPCODE_ASR_B_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASR_B_DN_MATCH  ((uint16_t)0xE000u)
#define AM_CPU_OPCODE_ASR_W_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASR_W_DN_MATCH  ((uint16_t)0xE040u)
#define AM_CPU_OPCODE_LSL_B_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSL_B_DN_MATCH  ((uint16_t)0xE108u)
#define AM_CPU_OPCODE_LSL_W_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSL_W_DN_MATCH  ((uint16_t)0xE148u)
#define AM_CPU_OPCODE_LSR_B_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSR_B_DN_MATCH  ((uint16_t)0xE008u)
#define AM_CPU_OPCODE_LSR_W_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSR_W_DN_MATCH  ((uint16_t)0xE048u)
#define AM_CPU_OPCODE_ROL_B_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROL_B_DN_MATCH  ((uint16_t)0xE118u)
#define AM_CPU_OPCODE_ROL_W_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROL_W_DN_MATCH  ((uint16_t)0xE158u)
#define AM_CPU_OPCODE_ROR_B_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROR_B_DN_MATCH  ((uint16_t)0xE018u)
#define AM_CPU_OPCODE_ROR_W_DN_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROR_W_DN_MATCH  ((uint16_t)0xE058u)
#define AM_CPU_OPCODE_ROXL_B_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXL_B_DN_MATCH ((uint16_t)0xE110u)
#define AM_CPU_OPCODE_ROXL_W_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXL_W_DN_MATCH ((uint16_t)0xE150u)
#define AM_CPU_OPCODE_ROXR_B_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXR_B_DN_MATCH ((uint16_t)0xE010u)
#define AM_CPU_OPCODE_ROXR_W_DN_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXR_W_DN_MATCH ((uint16_t)0xE050u)

/*
 * ASL/ASR/LSL/LSR/ROL/ROR/ROXL/ROXR .B/.W Dx,Dy handlers (Motorola
 * MC68000 Family Programmer's Reference Manual): R0259, the
 * register-count form's own byte/word "second wave" (mirroring
 * R0258's own quick-count byte/word batch, the natural symmetric
 * completion of the Shift/Rotate family's own encoding grid: 8
 * mnemonics x 2 count forms x 3 sizes, all now complete except for
 * Memory `<ea>` forms).
 *
 * Encoding: `MATCH = <quick-count .B/.W MATCH, R0258> | 0x0020` (bit
 * 5, the register-count flag) - the SAME bit-5 substitution R0249
 * already established converting `.L` quick-count into `.L`
 * register-count, applied here to R0258's own `.B`/`.W` quick-count
 * MATCH values instead. `MASK = 0xF1F8` unchanged (only the
 * count-source register field, bits 11-9, is wildcarded). Bit 5 sits
 * INSIDE `MASK`, so quick-count and register-count rows can never
 * collide by construction - re-confirmed by the same bit-inspection
 * argument R0249's own header comment already made for `.L`.
 *
 * The count is masked from the SAME 6-bit field (`Dx & 0x3F`, range
 * 0-63) at every size - re-confirmed directly from Musashi's own
 * `asr,8,r,.`/`lsr,8,r,.`/`ror,8,r,.`/`roxr,8,r,.` handlers (all read
 * `DX & 0x3f` verbatim, identical to their own `,32,r,.` siblings),
 * not narrowed to a smaller field just because the destination is
 * narrower.
 *
 * GENUINE NEW TERRITORY: register-count's own range (0-63) is far
 * wider than quick-count's own (1-8), so `.B`'s width (8) and `.W`'s
 * width (16) are reached and exceeded many times over within that
 * range - unlike quick-count's own R0258 finding, where `data ==
 * width` was a single narrow boundary point for `.B` alone. Each
 * mnemonic's own already-established `.L` three-way-branch shape
 * (R0249-R0252) is re-derived at the narrower widths, confirmed
 * against Musashi's own `,8,r,.`/`,16,r,.` handlers before any code
 * was written, and cross-checked by a standalone numerical
 * pre-verification program (5472 cases: 8 mnemonics x 2 widths x
 * nineteen representative count values spanning every mnemonic's own
 * critical thresholds x nine operand patterns x both `X`-starting-
 * states) before implementation:
 *
 * - ASL/LSL: `count < width` uses the general formula; `count >=
 *   width` collapses to 0, with `C`/`X` gated on `count == width`
 *   EXACTLY (bit 0 of the original value) and cleared unconditionally
 *   for any `count > width` - the SAME asymmetry already established
 *   at `.L` (R0249/R0250), restated here at `width = 8`/`16` instead
 *   of `32`. ASL's own V-flag additionally reduces to "the original
 *   value was nonzero" for the entire `count >= width` region,
 *   unconditional on the exact count - unchanged from `.L`.
 * - ASR: `count < width` uses the general sign-extending formula;
 *   `count >= width` collapses to all-1s (if the original value was
 *   negative) or all-0s (if not), with `C`/`X` gated UNCONDITIONALLY
 *   on the original sign alone - NOT gated on `count == width`
 *   exactly, the genuine asymmetry from ASL/LSL/LSR already
 *   established at `.L` (R0249), directly confirmed unchanged at
 *   `.B`/`.W` via Musashi's own `asr,8,r,.` handler (its own
 *   `count >= width` branch checks only `GET_MSB_8(src)`, never the
 *   exact shift value).
 * - LSR: mirrors ASL/LSL's own `count == width`-gated collapse
 *   exactly, substituting bit `(width-1)` of the original value for
 *   ASL's own bit 0 (the opposite end, matching LSR's own rightward
 *   direction).
 * - ROL/ROR: NO collapse branch at all - the shift is reduced
 *   PERIODICALLY via `orig_shift & (width - 1)` (`& 0x07` for `.B`,
 *   `& 0x0F` for `.W`; `width` is a power of 2, so a bitmask suffices,
 *   generalizing the `.L` form's own `& 0x1F`), directly confirmed via
 *   Musashi's own `ror,8,r,.` handler (`shift = orig_shift & 7`).
 *   When the reduced `effective_shift` is itself 0 (reachable at
 *   MULTIPLE `orig_shift` values within the 6-bit range for narrower
 *   widths - e.g. `orig_shift` = 8, 16, 24, 32, 40, 48, or 56 all give
 *   `effective_shift == 0` for `.B` - unlike `.L`'s own single such
 *   value, 32), the destination is a VALUE no-op but `C` is FRESHLY
 *   RECOMPUTED from a fixed bit of the original value (bit 0 for ROL,
 *   bit `width-1` for ROR) - restating R0251's own `orig_shift == 32`
 *   finding, now reachable via SEVERAL distinct `orig_shift` values
 *   rather than just one.
 * - ROXL/ROXR: `effective_shift = orig_shift % (width + 1)` (`% 9` for
 *   `.B`, `% 17` for `.W`, generalizing the `.L` form's own `% 33`),
 *   directly confirmed via Musashi's own `roxr,8,r,.`/`roxr,16,r,.`
 *   handlers (`shift = orig_shift % 9` / `% 17` respectively). `C`
 *   mirrors `X`'s own current value whenever `effective_shift == 0`,
 *   unchanged from the `.L` form's own established convention.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all sixteen of this
 * Release's own new MATCH values (`0xE120`/`0xE160`/`0xE020`/`0xE060`/
 * `0xE128`/`0xE168`/`0xE028`/`0xE068`/`0xE138`/`0xE178`/`0xE038`/
 * `0xE078`/`0xE130`/`0xE170`/`0xE030`/`0xE070`). Found ZERO existing
 * constants or handlers in this range.
 *
 * `tests/machine/test_cpu_{asl,asr,lsl,lsr,rol,ror,roxl,roxr}.c` are
 * all EXTENDED IN PLACE (not forked), matching every prior
 * Shift/Rotate Release's own extension convention.
 *
 * No new ADR. See releases/R0259_CPU_Shift_Rotate_Register_Byte_Word/specs/.
 */
#define AM_CPU_OPCODE_ASL_B_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASL_B_DN_R_MATCH  ((uint16_t)0xE120u)
#define AM_CPU_OPCODE_ASL_W_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASL_W_DN_R_MATCH  ((uint16_t)0xE160u)
#define AM_CPU_OPCODE_ASR_B_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASR_B_DN_R_MATCH  ((uint16_t)0xE020u)
#define AM_CPU_OPCODE_ASR_W_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ASR_W_DN_R_MATCH  ((uint16_t)0xE060u)
#define AM_CPU_OPCODE_LSL_B_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSL_B_DN_R_MATCH  ((uint16_t)0xE128u)
#define AM_CPU_OPCODE_LSL_W_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSL_W_DN_R_MATCH  ((uint16_t)0xE168u)
#define AM_CPU_OPCODE_LSR_B_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSR_B_DN_R_MATCH  ((uint16_t)0xE028u)
#define AM_CPU_OPCODE_LSR_W_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_LSR_W_DN_R_MATCH  ((uint16_t)0xE068u)
#define AM_CPU_OPCODE_ROL_B_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROL_B_DN_R_MATCH  ((uint16_t)0xE138u)
#define AM_CPU_OPCODE_ROL_W_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROL_W_DN_R_MATCH  ((uint16_t)0xE178u)
#define AM_CPU_OPCODE_ROR_B_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROR_B_DN_R_MATCH  ((uint16_t)0xE038u)
#define AM_CPU_OPCODE_ROR_W_DN_R_MASK   ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROR_W_DN_R_MATCH  ((uint16_t)0xE078u)
#define AM_CPU_OPCODE_ROXL_B_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXL_B_DN_R_MATCH ((uint16_t)0xE130u)
#define AM_CPU_OPCODE_ROXL_W_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXL_W_DN_R_MATCH ((uint16_t)0xE170u)
#define AM_CPU_OPCODE_ROXR_B_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXR_B_DN_R_MATCH ((uint16_t)0xE030u)
#define AM_CPU_OPCODE_ROXR_W_DN_R_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ROXR_W_DN_R_MATCH ((uint16_t)0xE070u)

/*
 * TST.B/.W/.L Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): R0260, a new mnemonic - the first following this session's
 * own comprehensive read-only status assessment of the entire CPU
 * against the full MC68000 specification, which flagged TST as one of
 * the highest-frequency real-world 68000 opcodes and, alongside
 * MOVEA, entirely unimplemented until now.
 *
 * Opens a brand-new opcode line (`0100 1010 ss mmm rrr`, top byte
 * `0x4A`) with zero coupling to the existing MOVE/ADD/SUB/CMP/AND/OR/
 * EOR/ADDQ/SUBQ/Bit-Manipulation/Shift-Rotate opcode surface - the
 * safest kind of "new mnemonic" Release, mirroring CLR's/NOT's own
 * R0006 precedent (a genuinely new single-operand opcode line) rather
 * than requiring any interaction with an already-frozen family's own
 * addressing-mode grid.
 *
 * Scoped to Dn destination only, all three sizes at once (unlike
 * CLR/NOT's own two-release B/W-then-L split at R0006/R0104): TST's
 * own CCR effect is width-independent in exactly the same way CLR's
 * own is (N/Z from the tested value, sign-extended for narrower
 * widths using the two-sided partial-width idiom already established
 * at MOVE.B/W R0009 and ADD.B/W R0013; V and C unconditionally
 * cleared; X unaffected) - there is no genuinely new per-size
 * derivation the way NOT's own byte/word forms needed (NOT computes a
 * fresh bitwise result per width; TST computes nothing at all, only
 * reads), so splitting this Release by size would not reduce risk the
 * way it did for CLR/NOT's own original two-release split.
 *
 * Encoding: size field (bits 7-6) `00`=byte, `01`=word, `10`=long
 * (`11` is reserved for TAS, a structurally adjacent but entirely
 * separate, still-unimplemented mnemonic occupying the SAME `0x4Axx`
 * top byte at a different size-field value - confirmed via direct bit
 * construction that TST's own three MATCH values, and TAS's own
 * eventual fourth, can never collide, since the size field is a
 * disjoint 2-bit space and `11` is excluded here entirely). Mode field
 * forced to `000` (Dn direct) for this Release's own Dn-only scope,
 * matching CLR's/NOT's own R0006 scope choice; register field free
 * (bits 2-0). `MASK = 0xFFF8` - the SAME tightest-wildcard shape
 * CLR's/NOT's own R0006 constants already established, only the
 * register field wildcarded.
 *
 *   TST.B Dn: 0100 1010 00 000 rrr  ->  MASK 0xFFF8, MATCH 0x4A00
 *   TST.W Dn: 0100 1010 01 000 rrr  ->  MASK 0xFFF8, MATCH 0x4A40
 *   TST.L Dn: 0100 1010 10 000 rrr  ->  MASK 0xFFF8, MATCH 0x4A80
 *
 * Real MC68000 hardware's own legal `<ea>` for TST is Dn plus every
 * data-alterable memory mechanism (An direct, immediate, and
 * PC-relative are explicitly ILLEGAL as a TST destination - PC-
 * relative because it is read-only control addressing being asked to
 * serve a "the destination is examined" role that still requires an
 * alterable operand class on real silicon, immediate and An direct
 * because TST's own semantics require a genuine data location to
 * test, not a compile-time constant or an address register). This
 * Release covers Dn only; the seven Memory `<ea>` mechanisms remain
 * out of scope, mirroring CLR's/NOT's own still-open Memory-`<ea>`
 * gap this session's own status assessment explicitly flagged.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for `0x4A00`/`0x4A40`/
 * `0x4A80`. Found ZERO existing constants or handlers in this range.
 *
 * New mnemonic, new file: `tests/machine/test_cpu_tst.c`.
 *
 * No new ADR. See releases/R0260_CPU_Test_Operand/specs/.
 */
#define AM_CPU_OPCODE_TST_B_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_B_MATCH ((uint16_t)0x4A00u)
#define AM_CPU_OPCODE_TST_W_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_W_MATCH ((uint16_t)0x4A40u)
#define AM_CPU_OPCODE_TST_L_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_L_MATCH ((uint16_t)0x4A80u)


/*
 * TST.B/.W/.L <ea> - Memory addressing forms (Motorola MC68000 Family
 * Programmer's Reference Manual): R0274. Closes the Memory `<ea>` gap
 * TST's own R0260 comment above explicitly flagged in advance - all
 * seven data-alterable forms, all three sizes, reusing MOVEA's own
 * `+0x008`-per-mode offset ladder (R0261) applied to TST's own Dn-form
 * base match values (`0x4A00`/`0x4A40`/`0x4A80`):
 *
 *   TST.B (An): MASK 0xFFF8, MATCH 0x4A10   (remaining six forms per
 *   size follow the identical ladder ADDI's own R0269 comment already
 *   states in full: PI +0x08, PD +0x10, DI +0x18, IX +0x20, AW +0x28
 *   (MASK 0xFFFF), AL +0x29 (MASK 0xFFFF), relative to the AI form).
 *
 * *** UNLIKE ADDI/SUBI/ANDI/ORI/EORI's OWN MEMORY FORMS (R0269-R0273)
 * AND LIKE CMPI's OWN MEMORY FORMS (R0267), TST's own memory forms
 * are READ-ONLY. *** TST reads its own destination and sets flags -
 * it never writes back, the same "read-only, never store" shape
 * TST's own Dn-only forms (R0260) already established for a register
 * destination, and CMPI's own memory forms (R0267) already established
 * for a memory destination (minus CMPI's own immediate operand: TST
 * has none - there is no second value to fetch at all, only the
 * destination itself).
 *
 * CCR: identical to TST's own Dn-only forms (R0260) - N/Z from the
 * value read, V/C UNCONDITIONALLY CLEARED, X UNTOUCHED - the same
 * simplified shape ANDI's/ORI's/EORI's own memory forms (R0271-R0273)
 * already established for a non-arithmetic operation. Reused verbatim
 * from handle_tst_{b,w,l}'s own formula; only the destination changed
 * from a register to a memory location.
 *
 * PC advancement, per form (opcode word + any ea extension width -
 * there is no immediate width to add, unlike every immediate-group
 * mnemonic's own R0269-R0273 shape): AI/PI/PD have no ea extension
 * word at all (`pc += 2`, identical to the Dn-only forms' own
 * increment); DI/IX/AW have exactly one 16-bit ea extension word
 * (`pc += 4`); AL has a 32-bit ea extension (`pc += 6`) - all three
 * increments are UNIFORM ACROSS SIZE (unlike CMPI's own table, where
 * `.L`'s own 4-byte immediate shifted every increment upward per
 * size), since TST has no immediate operand whose width could vary.
 *
 * Legal addressing modes, confirmed via direct fetch (Motorola/NXP-
 * derived instruction-set references): Data Register Direct plus the
 * seven data-alterable Memory `<ea>` forms - Address Register Direct,
 * Immediate, and PC-relative modes are explicitly illegal for TST on
 * the original MC68000 (An-direct and PC-relative were only added by
 * the 68020's own extended TST; this project targets the MC68000
 * specifically per the Manifest's own reference-hardware scope), the
 * same exclusion set CLR's/NOT's own R0264 and every immediate-group
 * memory-form Release (R0267, R0269-R0273) already established.
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all twenty-one of this
 * Release's own new MATCH values, AND the entire test tree. Found
 * ZERO existing constants, handlers, or literal test opcodes in this
 * range - including no collision with TAS's own still-unimplemented
 * `0x4AC0`-`0x4AFF` range (TAS reuses TST's own top byte and opmode,
 * repurposing the otherwise-illegal size-field value `11`; TST's own
 * MASK already fixes the size field within each row, so TAS's own
 * future opcode space is untouched by this Release regardless of
 * whether TAS is ever implemented).
 *
 * New mnemonic's own new destination surface: extends
 * `tests/machine/test_cpu_tst.c` in place (the existing Dn-only tests
 * already cover this mnemonic; the memory forms are added as their
 * own clearly-separated section, mirroring CMPI's own R0267 and every
 * immediate-group memory-form Release's own precedent).
 *
 * No new ADR. See releases/R0274_CPU_Tst_Address/specs/.
 */
#define AM_CPU_OPCODE_TST_B_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_B_AI_MATCH ((uint16_t)0x4A10u)
#define AM_CPU_OPCODE_TST_B_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_B_PI_MATCH ((uint16_t)0x4A18u)
#define AM_CPU_OPCODE_TST_B_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_B_PD_MATCH ((uint16_t)0x4A20u)
#define AM_CPU_OPCODE_TST_B_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_B_DI_MATCH ((uint16_t)0x4A28u)
#define AM_CPU_OPCODE_TST_B_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_B_IX_MATCH ((uint16_t)0x4A30u)
#define AM_CPU_OPCODE_TST_B_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_TST_B_AW_MATCH ((uint16_t)0x4A38u)
#define AM_CPU_OPCODE_TST_B_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_TST_B_AL_MATCH ((uint16_t)0x4A39u)
#define AM_CPU_OPCODE_TST_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_W_AI_MATCH ((uint16_t)0x4A50u)
#define AM_CPU_OPCODE_TST_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_W_PI_MATCH ((uint16_t)0x4A58u)
#define AM_CPU_OPCODE_TST_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_W_PD_MATCH ((uint16_t)0x4A60u)
#define AM_CPU_OPCODE_TST_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_W_DI_MATCH ((uint16_t)0x4A68u)
#define AM_CPU_OPCODE_TST_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_W_IX_MATCH ((uint16_t)0x4A70u)
#define AM_CPU_OPCODE_TST_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_TST_W_AW_MATCH ((uint16_t)0x4A78u)
#define AM_CPU_OPCODE_TST_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_TST_W_AL_MATCH ((uint16_t)0x4A79u)
#define AM_CPU_OPCODE_TST_L_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_L_AI_MATCH ((uint16_t)0x4A90u)
#define AM_CPU_OPCODE_TST_L_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_L_PI_MATCH ((uint16_t)0x4A98u)
#define AM_CPU_OPCODE_TST_L_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_L_PD_MATCH ((uint16_t)0x4AA0u)
#define AM_CPU_OPCODE_TST_L_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_L_DI_MATCH ((uint16_t)0x4AA8u)
#define AM_CPU_OPCODE_TST_L_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_TST_L_IX_MATCH ((uint16_t)0x4AB0u)
#define AM_CPU_OPCODE_TST_L_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_TST_L_AW_MATCH ((uint16_t)0x4AB8u)
#define AM_CPU_OPCODE_TST_L_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_TST_L_AL_MATCH ((uint16_t)0x4AB9u)

/*
 * MOVEA.W/.L <ea>,An (Motorola MC68000 Family Programmer's Reference
 * Manual): R0261, a new mnemonic - the second following this
 * session's own comprehensive status assessment, alongside TST
 * (R0260) one of the highest-frequency real-world 68000 opcodes and
 * entirely unimplemented until now.
 *
 * UNLIKE TST, MOVEA is structurally COUPLED to the already-frozen
 * MOVE opcode surface: it shares MOVE's own top-level format (`00 SS
 * DDD ddd sss rrr`), distinguished purely by the destination-mode
 * field (bits 8-6) = `001` (An direct) - the exact "MOVEA-style
 * adjacency hazard" every one of MOVE's own R0009/R0025-R0058
 * releases already anticipated and excluded by construction (their
 * own MASK values never match destination-mode-001; see this file's
 * own doc comments at every MOVE definition site, e.g. line 283,
 * 332, 411, 486, 642, 772, 913, 1044). Re-confirmed here by direct
 * bit-level review of every existing MOVE constant before writing any
 * new code: ZERO collision risk, not merely asserted from those
 * comments but independently re-verified.
 *
 * Size field: `11` = word, `10` = long (MOVE's own established, if
 * unusual, ordering - confirmed against the already-frozen
 * `AM_CPU_OPCODE_MOVE_L_DN_DN_MATCH = 0x2000` / `MOVE_W_DN_DN_MATCH =
 * 0x3000`). NO byte form exists on real hardware - an address
 * register cannot hold a byte-sized quantity, the same fact already
 * noted at MOVE's own R0009 doc comment (line 232) - so this
 * Release's own size-field space never touches `00`.
 *
 * CCR: MOVEA sets NO FLAGS AT ALL - confirmed directly from Musashi's
 * own `movea,16,.,.`/`movea,32,.,.` handlers, which contain zero
 * `FLAG_*` writes of any kind. This makes MOVEA's own CCR derivation
 * simpler than every prior mnemonic in this codebase, including TST
 * (which at least computes N/Z) - there is nothing to derive.
 *
 * MOVEA.W's own word form SIGN-EXTENDS into the full 32-bit
 * destination register - confirmed via Musashi's own `AX =
 * MAKE_INT_16(DY)` - UNLIKE ordinary MOVE.W into Dn, which never
 * sign-extends (the destination register's own upper 16 bits are
 * always preserved unchanged for MOVE.W, per the two-sided
 * partial-width idiom this codebase already established at R0009).
 * MOVEA.W's own destination An is therefore genuinely different: the
 * ENTIRE 32-bit register is replaced, not merely its own low word -
 * because address registers have no "upper bits preserved" concept
 * on real hardware; every write to An replaces the whole register.
 *
 * Source `<ea>`: all twelve legal MOVE source addressing forms - Dn,
 * An, (An), (An)+, -(An), d16(An), d8(An,Xn), abs.W, abs.L, d16(PC),
 * d8(PC,Xn), #imm - scoped together in ONE Release (unlike MOVE's own
 * original R0025-R0058 incremental rollout), since every one of these
 * addressing-mode READ computations is already fully proven,
 * unmodified, by MOVE's own existing handlers (R0025-R0058): this
 * Release reuses each one verbatim, only changing the destination
 * from `cpu->d[reg_dst]` to `write_address_register(cpu, reg_dst,
 * ...)` and adding word-form sign-extension. The Release Optimization
 * Protocol's own "batch aggressively when a pattern is proven"
 * clause applies at full strength here - there is no genuinely new
 * addressing computation anywhere in this Release.
 *
 * GENUINELY NEW ADDRESSING TERRITORY, despite the above: source An
 * DIRECT (mode `001`) has NEVER been implemented for ordinary MOVE in
 * this codebase (confirmed by `grep` - zero `AM_CPU_OPCODE_MOVE_*_AN_
 * *` constants exist anywhere) - MOVE's own destination cannot be An
 * (that is exactly MOVEA's own reason to exist), but MOVE's own
 * SOURCE certainly could legally be An on real hardware, and this
 * codebase simply never built that source form for MOVE. MOVEA is
 * therefore the FIRST instruction in this codebase's own history to
 * read An as a source register via `read_address_register` (correctly
 * resolving the A7/USP-SSP alias) for anything other than an address
 * COMPUTATION - here it is the operand's own value being moved, not
 * a base address being added to. Confirmed correct via direct
 * inspection of `read_address_register`'s own existing A7-resolution
 * logic (introduced R0022, reused unmodified here).
 *
 * Encoding: `base = (size << 12) | 0x0040 | (srcmode << 3) [|
 * srcreg for srcmode == 0b111]`, size = `0x3000` (word) or `0x2000`
 * (long). `MASK = 0xF1F8` for the seven register-based source forms
 * (Dn/An/(An)/(An)+/-(An)/d16(An)/d8(An,Xn) - only the destination
 * register, bits 11-9, and source register, bits 2-0, are
 * wildcarded); `MASK = 0xF1FF` for the five extension-word source
 * forms (abs.W/abs.L/d16(PC)/d8(PC,Xn)/#imm - only the destination
 * register is wildcarded, the source's own register field is fixed
 * since it distinguishes the five sub-forms from each other).
 *
 *   MOVEA.W Dn,An:         MASK 0xF1F8, MATCH 0x3040
 *   MOVEA.W An,An:         MASK 0xF1F8, MATCH 0x3048
 *   MOVEA.W (An),An:       MASK 0xF1F8, MATCH 0x3050
 *   MOVEA.W (An)+,An:      MASK 0xF1F8, MATCH 0x3058
 *   MOVEA.W -(An),An:      MASK 0xF1F8, MATCH 0x3060
 *   MOVEA.W (d16,An),An:   MASK 0xF1F8, MATCH 0x3068
 *   MOVEA.W (d8,An,Xn),An: MASK 0xF1F8, MATCH 0x3070
 *   MOVEA.W (xxx).W,An:    MASK 0xF1FF, MATCH 0x3078
 *   MOVEA.W (xxx).L,An:    MASK 0xF1FF, MATCH 0x3079
 *   MOVEA.W (d16,PC),An:   MASK 0xF1FF, MATCH 0x307A
 *   MOVEA.W (d8,PC,Xn),An: MASK 0xF1FF, MATCH 0x307B
 *   MOVEA.W #imm,An:       MASK 0xF1FF, MATCH 0x307C
 *   (MOVEA.L: same offsets, base 0x2040 instead of 0x3040)
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all twenty-four of this
 * Release's own new MATCH values. Found ZERO existing constants or
 * handlers in this range - independently re-confirming the "MOVEA
 * adjacency hazard already excluded" claim every prior MOVE doc
 * comment already made.
 *
 * New mnemonic, new file: `tests/machine/test_cpu_movea.c`.
 *
 * No new ADR. See releases/R0261_CPU_Movea/specs/.
 */
#define AM_CPU_OPCODE_MOVEA_W_DN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_W_DN_MATCH   ((uint16_t)0x3040u)
#define AM_CPU_OPCODE_MOVEA_W_AN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_W_AN_MATCH   ((uint16_t)0x3048u)
#define AM_CPU_OPCODE_MOVEA_W_AI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_W_AI_MATCH   ((uint16_t)0x3050u)
#define AM_CPU_OPCODE_MOVEA_W_PI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_W_PI_MATCH   ((uint16_t)0x3058u)
#define AM_CPU_OPCODE_MOVEA_W_PD_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_W_PD_MATCH   ((uint16_t)0x3060u)
#define AM_CPU_OPCODE_MOVEA_W_DI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_W_DI_MATCH   ((uint16_t)0x3068u)
#define AM_CPU_OPCODE_MOVEA_W_IX_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_W_IX_MATCH   ((uint16_t)0x3070u)
#define AM_CPU_OPCODE_MOVEA_W_AW_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVEA_W_AW_MATCH   ((uint16_t)0x3078u)
#define AM_CPU_OPCODE_MOVEA_W_AL_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVEA_W_AL_MATCH   ((uint16_t)0x3079u)
#define AM_CPU_OPCODE_MOVEA_W_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVEA_W_PCDI_MATCH ((uint16_t)0x307Au)
#define AM_CPU_OPCODE_MOVEA_W_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVEA_W_PCIX_MATCH ((uint16_t)0x307Bu)
#define AM_CPU_OPCODE_MOVEA_W_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVEA_W_IMM_MATCH  ((uint16_t)0x307Cu)
#define AM_CPU_OPCODE_MOVEA_L_DN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_L_DN_MATCH   ((uint16_t)0x2040u)
#define AM_CPU_OPCODE_MOVEA_L_AN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_L_AN_MATCH   ((uint16_t)0x2048u)
#define AM_CPU_OPCODE_MOVEA_L_AI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_L_AI_MATCH   ((uint16_t)0x2050u)
#define AM_CPU_OPCODE_MOVEA_L_PI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_L_PI_MATCH   ((uint16_t)0x2058u)
#define AM_CPU_OPCODE_MOVEA_L_PD_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_L_PD_MATCH   ((uint16_t)0x2060u)
#define AM_CPU_OPCODE_MOVEA_L_DI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_L_DI_MATCH   ((uint16_t)0x2068u)
#define AM_CPU_OPCODE_MOVEA_L_IX_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_MOVEA_L_IX_MATCH   ((uint16_t)0x2070u)
#define AM_CPU_OPCODE_MOVEA_L_AW_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVEA_L_AW_MATCH   ((uint16_t)0x2078u)
#define AM_CPU_OPCODE_MOVEA_L_AL_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVEA_L_AL_MATCH   ((uint16_t)0x2079u)
#define AM_CPU_OPCODE_MOVEA_L_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVEA_L_PCDI_MATCH ((uint16_t)0x207Au)
#define AM_CPU_OPCODE_MOVEA_L_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVEA_L_PCIX_MATCH ((uint16_t)0x207Bu)
#define AM_CPU_OPCODE_MOVEA_L_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_MOVEA_L_IMM_MATCH  ((uint16_t)0x207Cu)

/*
 * ADDA.W/.L <ea>,An and SUBA.W/.L <ea>,An (Motorola MC68000 Family
 * Programmer's Reference Manual): R0262. Two new mnemonics, batched
 * together since they share an identical shape - both live under
 * their own family's already-frozen top nibble (ADD = 0xD, SUB =
 * 0x9), distinguished from every already-implemented Dn/memory-
 * destination opmode by opmode field (bits 8-6) = `011` (word) or
 * `111` (long) - values ADD's/SUB's own R0059-R0122 releases never
 * used (Dn-destination: `000`/`001`/`010`; memory-destination:
 * `100`/`101`/`110`). Re-confirmed by direct review of ADD's/SUB's
 * own existing constants before writing any code, mirroring R0261's
 * own MOVEA-adjacency re-verification discipline: ZERO collision.
 *
 * CCR: ADDA/SUBA set NO FLAGS AT ALL - confirmed directly from
 * Musashi's own `adda,16/32,.,d/a/.`/`suba,16/32,.,d/a/.` handlers,
 * each a bare `*r_dst = MASK_OUT_ABOVE_32(*r_dst +/- src)` with zero
 * FLAG_* writes - the SAME "no flags" shape MOVEA (R0261) already
 * established, NOT assumed to transfer automatically but independently
 * re-confirmed here since ADDA/SUBA are genuinely different mnemonics
 * (CMPA, deferred to its own future Release, is different again: it
 * DOES set N/Z/V/C like ordinary CMP, confirmed via Musashi's own
 * `cmpa,16/32,.,.` handlers - this Release's own scope deliberately
 * excludes CMPA precisely because its own CCR shape needs its own
 * dedicated derivation, not because of any encoding difficulty).
 *
 * UNLIKE MOVEA's own word-form sign-extension (which sign-extends the
 * MOVED VALUE itself before writing it), ADDA.W/SUBA.W sign-extend
 * ONLY THE SOURCE OPERAND before combining it with An's own EXISTING
 * value - confirmed via Musashi's own `MAKE_INT_16(src)` appearing
 * inside the addition/subtraction expression itself, not applied to
 * the final result. This is a genuine accumulation (`An = An +/-
 * sign_extend(source)`), not an overwrite - the destination's own
 * prior value is a real operand, unlike MOVEA where it is discarded
 * entirely. No `.B` form exists for either mnemonic on real hardware,
 * same fact as MOVEA's own non-existent byte form.
 *
 *   ADDA.W Dn,An: MASK 0xF1F8, MATCH 0xD0C0   ADDA.L Dn,An: MASK 0xF1F8, MATCH 0xD1C0
 *   SUBA.W Dn,An: MASK 0xF1F8, MATCH 0x90C0   SUBA.L Dn,An: MASK 0xF1F8, MATCH 0x91C0
 *   (remaining eleven source forms per mnemonic/size: same +0x008
 *   per-mode offset ladder R0261's own MOVEA already established -
 *   An/+0x008, (An)/+0x010, (An)+/+0x018, -(An)/+0x020, d16(An)/+0x028,
 *   d8(An,Xn)/+0x030, then mode=111: abs.W/+0x038, abs.L/+0x039,
 *   d16(PC)/+0x03A, d8(PC,Xn)/+0x03B, #imm/+0x03C; MASK=0xF1FF for the
 *   five mode-111 forms)
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all forty-eight of this
 * Release's own new MATCH values. Found ZERO existing constants or
 * handlers in this range.
 *
 * New mnemonics, new files: `tests/machine/test_cpu_adda.c`,
 * `tests/machine/test_cpu_suba.c`.
 *
 * No new ADR. See releases/R0262_CPU_Add_Sub_Address/specs/.
 */
#define AM_CPU_OPCODE_ADDA_W_DN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_W_DN_MATCH   ((uint16_t)0xD0C0u)
#define AM_CPU_OPCODE_ADDA_W_AN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_W_AN_MATCH   ((uint16_t)0xD0C8u)
#define AM_CPU_OPCODE_ADDA_W_AI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_W_AI_MATCH   ((uint16_t)0xD0D0u)
#define AM_CPU_OPCODE_ADDA_W_PI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_W_PI_MATCH   ((uint16_t)0xD0D8u)
#define AM_CPU_OPCODE_ADDA_W_PD_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_W_PD_MATCH   ((uint16_t)0xD0E0u)
#define AM_CPU_OPCODE_ADDA_W_DI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_W_DI_MATCH   ((uint16_t)0xD0E8u)
#define AM_CPU_OPCODE_ADDA_W_IX_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_W_IX_MATCH   ((uint16_t)0xD0F0u)
#define AM_CPU_OPCODE_ADDA_W_AW_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDA_W_AW_MATCH   ((uint16_t)0xD0F8u)
#define AM_CPU_OPCODE_ADDA_W_AL_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDA_W_AL_MATCH   ((uint16_t)0xD0F9u)
#define AM_CPU_OPCODE_ADDA_W_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDA_W_PCDI_MATCH ((uint16_t)0xD0FAu)
#define AM_CPU_OPCODE_ADDA_W_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDA_W_PCIX_MATCH ((uint16_t)0xD0FBu)
#define AM_CPU_OPCODE_ADDA_W_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDA_W_IMM_MATCH  ((uint16_t)0xD0FCu)
#define AM_CPU_OPCODE_ADDA_L_DN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_L_DN_MATCH   ((uint16_t)0xD1C0u)
#define AM_CPU_OPCODE_ADDA_L_AN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_L_AN_MATCH   ((uint16_t)0xD1C8u)
#define AM_CPU_OPCODE_ADDA_L_AI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_L_AI_MATCH   ((uint16_t)0xD1D0u)
#define AM_CPU_OPCODE_ADDA_L_PI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_L_PI_MATCH   ((uint16_t)0xD1D8u)
#define AM_CPU_OPCODE_ADDA_L_PD_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_L_PD_MATCH   ((uint16_t)0xD1E0u)
#define AM_CPU_OPCODE_ADDA_L_DI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_L_DI_MATCH   ((uint16_t)0xD1E8u)
#define AM_CPU_OPCODE_ADDA_L_IX_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_ADDA_L_IX_MATCH   ((uint16_t)0xD1F0u)
#define AM_CPU_OPCODE_ADDA_L_AW_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDA_L_AW_MATCH   ((uint16_t)0xD1F8u)
#define AM_CPU_OPCODE_ADDA_L_AL_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDA_L_AL_MATCH   ((uint16_t)0xD1F9u)
#define AM_CPU_OPCODE_ADDA_L_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDA_L_PCDI_MATCH ((uint16_t)0xD1FAu)
#define AM_CPU_OPCODE_ADDA_L_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDA_L_PCIX_MATCH ((uint16_t)0xD1FBu)
#define AM_CPU_OPCODE_ADDA_L_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_ADDA_L_IMM_MATCH  ((uint16_t)0xD1FCu)
#define AM_CPU_OPCODE_SUBA_W_DN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_W_DN_MATCH   ((uint16_t)0x90C0u)
#define AM_CPU_OPCODE_SUBA_W_AN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_W_AN_MATCH   ((uint16_t)0x90C8u)
#define AM_CPU_OPCODE_SUBA_W_AI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_W_AI_MATCH   ((uint16_t)0x90D0u)
#define AM_CPU_OPCODE_SUBA_W_PI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_W_PI_MATCH   ((uint16_t)0x90D8u)
#define AM_CPU_OPCODE_SUBA_W_PD_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_W_PD_MATCH   ((uint16_t)0x90E0u)
#define AM_CPU_OPCODE_SUBA_W_DI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_W_DI_MATCH   ((uint16_t)0x90E8u)
#define AM_CPU_OPCODE_SUBA_W_IX_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_W_IX_MATCH   ((uint16_t)0x90F0u)
#define AM_CPU_OPCODE_SUBA_W_AW_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBA_W_AW_MATCH   ((uint16_t)0x90F8u)
#define AM_CPU_OPCODE_SUBA_W_AL_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBA_W_AL_MATCH   ((uint16_t)0x90F9u)
#define AM_CPU_OPCODE_SUBA_W_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBA_W_PCDI_MATCH ((uint16_t)0x90FAu)
#define AM_CPU_OPCODE_SUBA_W_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBA_W_PCIX_MATCH ((uint16_t)0x90FBu)
#define AM_CPU_OPCODE_SUBA_W_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBA_W_IMM_MATCH  ((uint16_t)0x90FCu)
#define AM_CPU_OPCODE_SUBA_L_DN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_L_DN_MATCH   ((uint16_t)0x91C0u)
#define AM_CPU_OPCODE_SUBA_L_AN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_L_AN_MATCH   ((uint16_t)0x91C8u)
#define AM_CPU_OPCODE_SUBA_L_AI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_L_AI_MATCH   ((uint16_t)0x91D0u)
#define AM_CPU_OPCODE_SUBA_L_PI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_L_PI_MATCH   ((uint16_t)0x91D8u)
#define AM_CPU_OPCODE_SUBA_L_PD_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_L_PD_MATCH   ((uint16_t)0x91E0u)
#define AM_CPU_OPCODE_SUBA_L_DI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_L_DI_MATCH   ((uint16_t)0x91E8u)
#define AM_CPU_OPCODE_SUBA_L_IX_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_SUBA_L_IX_MATCH   ((uint16_t)0x91F0u)
#define AM_CPU_OPCODE_SUBA_L_AW_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBA_L_AW_MATCH   ((uint16_t)0x91F8u)
#define AM_CPU_OPCODE_SUBA_L_AL_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBA_L_AL_MATCH   ((uint16_t)0x91F9u)
#define AM_CPU_OPCODE_SUBA_L_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBA_L_PCDI_MATCH ((uint16_t)0x91FAu)
#define AM_CPU_OPCODE_SUBA_L_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBA_L_PCIX_MATCH ((uint16_t)0x91FBu)
#define AM_CPU_OPCODE_SUBA_L_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_SUBA_L_IMM_MATCH  ((uint16_t)0x91FCu)

/*
 * CMPA.W/.L <ea>,An (Motorola MC68000 Family Programmer's Reference
 * Manual): R0263. The mnemonic deliberately EXCLUDED from R0262's own
 * ADDA/SUBA batch precisely because its own CCR shape needed its own
 * dedicated derivation. Lives under CMP's own already-frozen top
 * nibble (0xB), distinguished from CMP's own Dn-destination opmodes
 * (`000`/`001`/`010` byte/word/long) and from CMPM's own fixed
 * predecrement-both-operands shape (opmode `001`, ea-mode forced to
 * `001`) by opmode `011` (word) / `111` (long) - the SAME two opmode
 * values ADDA/SUBA already proved collision-free against their own
 * families in R0262. CMPM does not exist in this codebase yet (no
 * `AM_CPU_OPCODE_CMPM_*` constant, confirmed via grep before writing
 * this block) - ruled out here only as a FUTURE non-collision, since
 * CMPM's own eventual encoding will use ea-mode `001` specifically,
 * never reachable through this Release's own general `<ea>` field.
 *
 * CCR: CMPA DOES set flags - genuinely different from ADDA's/SUBA's
 * own no-flags-at-all shape, confirmed via Musashi's own `cmpa,16/32,
 * .,.` handlers, which compute `res = dst - src` and set N/Z/V/C
 * through the SAME 32-bit SUB flag formulas `handle_cmp_l_dn_dn`
 * (R0015) already uses - reused verbatim here, not re-derived from
 * scratch. X is explicitly NOT touched, matching every CMP handler's
 * own established convention. **Genuinely new confirmation**: for the
 * WORD form, Musashi computes flags at FULL 32-BIT width using the
 * sign-extended 16-bit source against the complete 32-bit An value
 * (`NFLAG_32`/`VFLAG_SUB_32`/`CFLAG_SUB_32` even in the `,16,` variant)
 * - CMPA.W does NOT compute flags at 16-bit width the way CMP.W Dn,Dn
 * does at its own operand width. This is the one true "new question"
 * this Release answers, since MOVEA/ADDA/SUBA never combined a
 * partial-width source with a full-width flag computation together.
 *
 * Sign-extension / no-writeback: the word form sign-extends ONLY the
 * SOURCE operand (identical to ADDA's/SUBA's own shape, confirmed via
 * Musashi's own `MAKE_INT_16(src)` inside the subtraction expression),
 * but unlike ADDA/SUBA, the computed difference is NEVER stored - An
 * itself is left completely unmodified, the same "compute for flags
 * only" discipline `handle_cmp_l_dn_dn` already established. CMPA is
 * therefore the union of ADDA's own operand-fetch machinery (all
 * twelve source addressing forms, reused verbatim from R0262) with
 * CMP's own flag-computation machinery (reused verbatim from R0015) -
 * no new fetch logic and no new flag formula, only recombination.
 *
 *   CMPA.W Dn,An: MASK 0xF1F8, MATCH 0xB0C0   CMPA.L Dn,An: MASK 0xF1F8, MATCH 0xB1C0
 *   (remaining eleven source forms per size: the SAME +0x008 per-mode
 *   offset ladder R0261's MOVEA and R0262's ADDA/SUBA already
 *   established - An/+0x008, (An)/+0x010, (An)+/+0x018, -(An)/+0x020,
 *   d16(An)/+0x028, d8(An,Xn)/+0x030, then mode=111: abs.W/+0x038,
 *   abs.L/+0x039, d16(PC)/+0x03A, d8(PC,Xn)/+0x03B, #imm/+0x03C;
 *   MASK=0xF1FF for the five mode-111 forms)
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all twenty-four of this
 * Release's own new MATCH values. Found ZERO existing constants or
 * handlers in this range.
 *
 * New mnemonic, new file: `tests/machine/test_cpu_cmpa.c`.
 *
 * No new ADR. See releases/R0263_CPU_Cmp_Address/specs/.
 */
#define AM_CPU_OPCODE_CMPA_W_DN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_W_DN_MATCH   ((uint16_t)0xB0C0u)
#define AM_CPU_OPCODE_CMPA_W_AN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_W_AN_MATCH   ((uint16_t)0xB0C8u)
#define AM_CPU_OPCODE_CMPA_W_AI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_W_AI_MATCH   ((uint16_t)0xB0D0u)
#define AM_CPU_OPCODE_CMPA_W_PI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_W_PI_MATCH   ((uint16_t)0xB0D8u)
#define AM_CPU_OPCODE_CMPA_W_PD_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_W_PD_MATCH   ((uint16_t)0xB0E0u)
#define AM_CPU_OPCODE_CMPA_W_DI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_W_DI_MATCH   ((uint16_t)0xB0E8u)
#define AM_CPU_OPCODE_CMPA_W_IX_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_W_IX_MATCH   ((uint16_t)0xB0F0u)
#define AM_CPU_OPCODE_CMPA_W_AW_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMPA_W_AW_MATCH   ((uint16_t)0xB0F8u)
#define AM_CPU_OPCODE_CMPA_W_AL_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMPA_W_AL_MATCH   ((uint16_t)0xB0F9u)
#define AM_CPU_OPCODE_CMPA_W_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMPA_W_PCDI_MATCH ((uint16_t)0xB0FAu)
#define AM_CPU_OPCODE_CMPA_W_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMPA_W_PCIX_MATCH ((uint16_t)0xB0FBu)
#define AM_CPU_OPCODE_CMPA_W_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMPA_W_IMM_MATCH  ((uint16_t)0xB0FCu)
#define AM_CPU_OPCODE_CMPA_L_DN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_L_DN_MATCH   ((uint16_t)0xB1C0u)
#define AM_CPU_OPCODE_CMPA_L_AN_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_L_AN_MATCH   ((uint16_t)0xB1C8u)
#define AM_CPU_OPCODE_CMPA_L_AI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_L_AI_MATCH   ((uint16_t)0xB1D0u)
#define AM_CPU_OPCODE_CMPA_L_PI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_L_PI_MATCH   ((uint16_t)0xB1D8u)
#define AM_CPU_OPCODE_CMPA_L_PD_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_L_PD_MATCH   ((uint16_t)0xB1E0u)
#define AM_CPU_OPCODE_CMPA_L_DI_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_L_DI_MATCH   ((uint16_t)0xB1E8u)
#define AM_CPU_OPCODE_CMPA_L_IX_MASK    ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPA_L_IX_MATCH   ((uint16_t)0xB1F0u)
#define AM_CPU_OPCODE_CMPA_L_AW_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMPA_L_AW_MATCH   ((uint16_t)0xB1F8u)
#define AM_CPU_OPCODE_CMPA_L_AL_MASK    ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMPA_L_AL_MATCH   ((uint16_t)0xB1F9u)
#define AM_CPU_OPCODE_CMPA_L_PCDI_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMPA_L_PCDI_MATCH ((uint16_t)0xB1FAu)
#define AM_CPU_OPCODE_CMPA_L_PCIX_MASK  ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMPA_L_PCIX_MATCH ((uint16_t)0xB1FBu)
#define AM_CPU_OPCODE_CMPA_L_IMM_MASK   ((uint16_t)0xF1FFu)
#define AM_CPU_OPCODE_CMPA_L_IMM_MATCH  ((uint16_t)0xB1FCu)

/*
 * CMPM.B/.W/.L (Ay)+,(Ax)+ (Compare Memory to Memory) (Motorola
 * MC68000 Family Programmer's Reference Manual): R0287. Structurally
 * DISTINCT from CMPA despite the similar name - CMPM has exactly ONE
 * addressing shape, architecturally fixed (always both operands
 * postincrement-addressed), not a general `<ea>` field - so there is
 * no "seven data-alterable forms" dimension the way CLR/TST/CMPI
 * have. All three sizes fit in one small, self-contained Release.
 *
 *   1011 xxx 1 ss 001 yyy   (xxx=Ax destination, ss=size, yyy=Ay source)
 *
 * Lives WITHIN EOR's own opmode range (top nibble 0xB, opmode values
 * 4/5/6 shared between EOR and CMPM) but is disambiguated by mode
 * field bits 5-3 fixed at `001` - "An-direct" is never a legal EOR
 * destination (EOR's own destination must be data-alterable), so
 * Motorola repurposed this otherwise-unreachable mode value as CMPM's
 * own discriminator. Confirmed via bit-level derivation AND
 * independently corroborated by two regression canaries already
 * living in this codebase's own history: `test_cpu_eor.c`'s own
 * `OPCODE_CMPM_{B,W,L}_SHAPE` constants (0xB108/0xB148/0xB188,
 * originally written to assert these exact values return
 * AM_ERROR_OPCODE_NOT_IMPLEMENTED through EOR's own dispatch) and
 * `test_cpu_cmp.c`'s own discussion of this same opmode/mode
 * boundary. This Release makes those two constants real for the
 * first time - see the "own regression opcode now real" correction
 * this necessitates in `test_cpu_eor.c`, the same R0018/R0263
 * precedent.
 *
 *   CMPM.B (Ay)+,(Ax)+: MASK 0xF1F8, MATCH 0xB108
 *   CMPM.W (Ay)+,(Ax)+: MASK 0xF1F8, MATCH 0xB148
 *   CMPM.L (Ay)+,(Ax)+: MASK 0xF1F8, MATCH 0xB188
 *
 * Semantics: computes `Ax_value - Ay_value` (destination minus
 * source, the same direction ordinary CMP/CMPA already use) for
 * flags ONLY - the result is never stored, the same "compute but
 * never write back" shape CMP/CMPA already established. Reuses
 * handle_cmp_{b,w,l}_dn_dn's own exact N/Z/V/C formula verbatim - X
 * is explicitly NOT touched, the defining CMP-family (not ADD/SUB-
 * family) distinction those handlers already established.
 *
 * *** Side effect, unconditional on the compare result: BOTH address
 * registers are postincremented by the operand's own size in bytes
 * (byte=`postincrement_byte_amount` per-register, honoring the A7-
 * stays-word-aligned exception; word=+2; long=+4). Ay (source) is
 * read and postincremented FIRST, then Ax (destination) is read and
 * postincremented SECOND - the same "source's own side effect
 * happens first" ordering CMPA's own postincrement handlers already
 * establish. Each postincrement commits independently, immediately
 * after its own successful read - the same "commit only after
 * success" idiom every postincrement handler in this codebase already
 * honors - so a second-read (Ax) failure leaves Ay's own already-
 * committed postincrement standing, deliberately NOT rolled back:
 * this is not a partial-failure bug to guard against, it is the
 * architecturally correct behavior by construction, the same real-
 * hardware "each operand fetch is its own committed bus cycle" shape.
 * ***
 *
 * *** THE FIRST INSTRUCTION IN THIS CODEBASE TO PERFORM TWO
 * INDEPENDENT FALLIBLE MEMORY READS, EACH WITH ITS OWN ADDRESS-
 * REGISTER SIDE EFFECT, WITHIN A SINGLE INSTRUCTION EXECUTION. ***
 * Every existing MOVE handler anchors one side to Dn (register-
 * direct); CMPA's own postincrement handlers postincrement only the
 * SOURCE, with the destination a plain register read. This makes the
 * same-register case (`CMPM.W (A3)+,(A3)+`, legal on real hardware)
 * a genuinely new correctness risk worth its own dedicated test: Ay
 * is read from A3's ORIGINAL address and A3 is incremented once, THEN
 * Ax is read from A3's NOW-ALREADY-INCREMENTED address and A3 is
 * incremented a second time - the destination read genuinely observes
 * the source read's own side effect, and A3 ends up advanced by
 * TWICE the operand size, not once.
 *
 * No new ADR. See releases/R0287_CPU_Compare_Memory/specs/.
 */
#define AM_CPU_OPCODE_CMPM_B_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPM_B_MATCH ((uint16_t)0xB108u)
#define AM_CPU_OPCODE_CMPM_W_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPM_W_MATCH ((uint16_t)0xB148u)
#define AM_CPU_OPCODE_CMPM_L_MASK  ((uint16_t)0xF1F8u)
#define AM_CPU_OPCODE_CMPM_L_MATCH ((uint16_t)0xB188u)

/*
 * CMPI.B/.W/.L #imm,Dn (Motorola MC68000 Family Programmer's Reference
 * Manual): R0265. The FIRST instruction in this codebase's own history
 * to open the immediate-group opcode nibble (top nibble `0000`) - a
 * genuinely new opcode region, entirely distinct from every mnemonic
 * implemented so far. Scoped conservatively to Dn-only, per the
 * Release Optimization Protocol's own "scope conservatively when
 * genuinely new architecture is introduced" clause: CMPI's own memory
 * `<ea>` forms, and the sibling immediate-group mnemonics (ADDI/SUBI/
 * ANDI/ORI/EORI, plus ANDI/ORI/EORI to CCR/SR), are deliberately
 * deferred to their own future Releases once this Release's own
 * opcode-shape and immediate-fetch-sequencing groundwork is proven.
 *
 * *** GENUINELY DIFFERENT FROM THE ALREADY-IMPLEMENTED "CMP #imm,Dn"
 * SHAPE ***: this codebase already implements
 * `AM_CPU_OPCODE_CMP_{B,W,L}_IMM_DN` (R0015-era), which is CMP's own
 * GENERAL opcode (top nibble `0xB`) with its own EA field set to
 * immediate mode (mode=111, reg=100) - a real, independently legal
 * 68000 encoding, since immediate addressing is a legal SOURCE for
 * CMP's own general opcode. CMPI is a WHOLLY SEPARATE, dedicated
 * opcode (top nibble `0000`, specifically byte `0x0C`) that real
 * assemblers conventionally emit for "CMP #imm,Dn" source syntax -
 * confirmed via direct verification (not assumed from the similar
 * surface effect) that this is a second, genuinely distinct encoding
 * for a closely related but separately-specified real instruction,
 * not a redundant re-implementation of the same opcode under a new
 * name. Both coexist as legal, independently-decoded 68000
 * instructions.
 *
 * Encoding: `0000 1100 ss 000 rrr` (Dn-only this Release: mode field
 * fixed at `000`). `ss` = 00 (byte) / 01 (word) / 10 (long), the same
 * size-field position and step-value convention MOVE's own R0009 and
 * ADD's own R0013 already established.
 *
 *   CMPI.B Dn: MASK 0xFFF8, MATCH 0x0C00
 *   CMPI.W Dn: MASK 0xFFF8, MATCH 0x0C40
 *   CMPI.L Dn: MASK 0xFFF8, MATCH 0x0C80
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for the `0x0C` opcode byte.
 * Found ZERO existing constants or handlers anywhere in this range -
 * confirmed this is virgin territory, not just assumed from the
 * opcode map. Bit Manipulation's own immediate-bit-number forms
 * (BTST/BCHG/BCLR/BSET #imm,<ea>, R0254-R0257) live at top byte
 * `0x08` (`0000 1000 oo mmm rrr`) - a structurally adjacent but
 * distinct region, confirmed non-colliding by direct bit comparison.
 *
 * CCR: identical to CMP's own established formula - N/Z/V/C set from
 * `Dn - immediate`, X unaffected. Reused verbatim from
 * handle_cmp_l_imm_dn's own formula (R0015-era), since CMPI's own
 * real-hardware flag behavior is identical to ordinary CMP's - the
 * only genuinely new thing this Release introduces is the opcode
 * SHAPE and its own immediate-fetch sequencing, not a new flag
 * formula.
 *
 * Byte form: only the LOW BYTE of the 16-bit immediate extension word
 * is used, per the 68000's own never-odd-length-instruction rule -
 * same convention CMP.B's own immediate form (R0015-era) already
 * established. Word form uses the full 16-bit extension word. Long
 * form uses a full 32-bit (two-word) immediate.
 *
 * PC advancement: pc += 4 for `.B`/`.W` (opcode word + one 16-bit
 * immediate extension word), pc += 6 for `.L` (opcode word + two
 * 16-bit words forming the 32-bit immediate) - same shape CMP's own
 * immediate form already established.
 *
 * New mnemonic, extends `tests/machine/test_cpu_cmp.c` in place (same
 * file already covers CMP's own immediate-EA form - CMPI's own tests
 * are added as their own clearly-separated section, not interleaved).
 *
 * No new ADR. See releases/R0265_CPU_Cmpi_Register/specs/.
 */
#define AM_CPU_OPCODE_CMPI_B_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_B_DN_MATCH ((uint16_t)0x0C00u)
#define AM_CPU_OPCODE_CMPI_W_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_W_DN_MATCH ((uint16_t)0x0C40u)
#define AM_CPU_OPCODE_CMPI_L_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_L_DN_MATCH ((uint16_t)0x0C80u)

/*
 * CMPI.B/.W/.L #imm,<ea> - Memory addressing forms (Motorola MC68000
 * Family Programmer's Reference Manual): R0267. Closes CMPI's own
 * Dn-only gap (R0265) across the same seven data-alterable forms
 * CLR's/NOT's own R0264 already proved: (An), (An)+, -(An), (d16,An),
 * (d8,An,Xn), (xxx).W, (xxx).L (An-direct, PC-relative, and immediate
 * are all illegal ea for CMPI on real hardware, matching CLR's/NOT's
 * own scope exactly). Reuses the SAME +0x008-per-mode offset ladder
 * R0261's own MOVEA first established, applied to CMPI's own Dn-form
 * base match values (`0x0C00`/`0x0C40`/`0x0C80`).
 *
 *   CMPI.B (An): MASK 0xFFF8, MATCH 0x0C10   (remaining six forms per
 *   size use the offset ladder: AI=+0x10, PI=+0x18, PD=+0x20,
 *   DI=+0x28, IX=+0x30, then mode=111: AW=+0x38, AL=+0x39;
 *   MASK=0xFFFF for AW/AL, matching CLR's/NOT's own R0264 precedent)
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all twenty-one of this
 * Release's own new MATCH values. Found ZERO existing constants or
 * handlers in this range.
 *
 * CCR: identical to CMPI's own Dn-only forms (R0265) and to ordinary
 * CMP's own formula - N/Z/V/C from `<ea> - immediate`, X unaffected.
 * The read value from `<ea>` is NEVER written back, the same
 * "compute for flags only" discipline every CMP-family handler in
 * this codebase already establishes.
 *
 * *** GENUINELY NEW QUESTION THIS RELEASE ANSWERS: extension-word
 * ORDERING when an instruction carries BOTH an immediate operand AND
 * an addressing-mode extension word. *** No prior handler in this
 * codebase's own history needed both at once - CMPI's own Dn-only
 * forms (R0265) need an immediate but no ea extension word (Dn has
 * none); every existing memory-form handler (ADDA, CMPA, CLR, NOT,
 * etc.) needs an ea extension word but no immediate. Confirmed via
 * direct derivation from the Motorola opcode format: the IMMEDIATE
 * OPERAND always occupies the extension word(s) immediately following
 * the opcode word (at `pc+2`, one word for `.B`/`.W`, two words for
 * `.L`), and any ADDRESSING-MODE extension word (displacement, brief
 * extension word, or absolute address) follows AFTER the immediate,
 * at `pc + 2 + immediate_width`. This ordering is fixed by the
 * instruction format itself (the immediate group's own general shape
 * places `#imm` before `<ea>` in the operand list, and 68000
 * extension words are always laid out in the SAME left-to-right order
 * as the operands they belong to) - re-derived explicitly here rather
 * than guessed, since getting this backwards would silently
 * misinterpret every multi-extension-word CMPI memory-form opcode.
 *
 * PC advancement, per form (opcode word + immediate width + ea
 * extension width): AI/PI/PD have no ea extension word (`pc += 4` for
 * `.B`/`.W`, `pc += 6` for `.L`); DI/IX/AW have exactly one 16-bit ea
 * extension word (`pc += 6` for `.B`/`.W`, `pc += 8` for `.L`); AL has
 * a 32-bit ea extension (`pc += 8` for `.B`/`.W`, `pc += 10` for
 * `.L`).
 *
 * New mnemonic's own new addressing surface: extends
 * `tests/machine/test_cpu_cmpi.c` (new file, since CMPI's own Dn-only
 * tests already live inside `test_cpu_cmp.c` per R0265's own
 * clearly-separated-section precedent, but CMPI's own memory-form
 * battery is large enough to warrant its own dedicated file, mirroring
 * MOVEA's/ADDA's/CMPA's own "new mnemonic, new file" precedent applied
 * here to CMPI's own second wave).
 *
 * No new ADR. See releases/R0267_CPU_Cmpi_Address/specs/.
 */
#define AM_CPU_OPCODE_CMPI_B_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_B_AI_MATCH ((uint16_t)0x0C10u)
#define AM_CPU_OPCODE_CMPI_B_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_B_PI_MATCH ((uint16_t)0x0C18u)
#define AM_CPU_OPCODE_CMPI_B_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_B_PD_MATCH ((uint16_t)0x0C20u)
#define AM_CPU_OPCODE_CMPI_B_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_B_DI_MATCH ((uint16_t)0x0C28u)
#define AM_CPU_OPCODE_CMPI_B_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_B_IX_MATCH ((uint16_t)0x0C30u)
#define AM_CPU_OPCODE_CMPI_B_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CMPI_B_AW_MATCH ((uint16_t)0x0C38u)
#define AM_CPU_OPCODE_CMPI_B_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CMPI_B_AL_MATCH ((uint16_t)0x0C39u)
#define AM_CPU_OPCODE_CMPI_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_W_AI_MATCH ((uint16_t)0x0C50u)
#define AM_CPU_OPCODE_CMPI_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_W_PI_MATCH ((uint16_t)0x0C58u)
#define AM_CPU_OPCODE_CMPI_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_W_PD_MATCH ((uint16_t)0x0C60u)
#define AM_CPU_OPCODE_CMPI_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_W_DI_MATCH ((uint16_t)0x0C68u)
#define AM_CPU_OPCODE_CMPI_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_W_IX_MATCH ((uint16_t)0x0C70u)
#define AM_CPU_OPCODE_CMPI_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CMPI_W_AW_MATCH ((uint16_t)0x0C78u)
#define AM_CPU_OPCODE_CMPI_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CMPI_W_AL_MATCH ((uint16_t)0x0C79u)
#define AM_CPU_OPCODE_CMPI_L_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_L_AI_MATCH ((uint16_t)0x0C90u)
#define AM_CPU_OPCODE_CMPI_L_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_L_PI_MATCH ((uint16_t)0x0C98u)
#define AM_CPU_OPCODE_CMPI_L_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_L_PD_MATCH ((uint16_t)0x0CA0u)
#define AM_CPU_OPCODE_CMPI_L_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_L_DI_MATCH ((uint16_t)0x0CA8u)
#define AM_CPU_OPCODE_CMPI_L_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_CMPI_L_IX_MATCH ((uint16_t)0x0CB0u)
#define AM_CPU_OPCODE_CMPI_L_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CMPI_L_AW_MATCH ((uint16_t)0x0CB8u)
#define AM_CPU_OPCODE_CMPI_L_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_CMPI_L_AL_MATCH ((uint16_t)0x0CB9u)

/*
 * ORI.B/.W/.L #imm,Dn, ANDI.B/.W/.L #imm,Dn, SUBI.B/.W/.L #imm,Dn,
 * ADDI.B/.W/.L #imm,Dn, EORI.B/.W/.L #imm,Dn (Motorola MC68000 Family
 * Programmer's Reference Manual): R0266. Batches five mnemonics
 * aggressively behind R0265's own now-proven immediate-group opcode
 * shape (top nibble 0000, mode field fixed at 000 for this Release's
 * own Dn-only scope, same immediate-fetch-before-EA sequencing CMPI
 * already established) - per the Release Optimization Protocol's own
 * "batch aggressively on a proven pattern" clause, since the only
 * genuinely new question CMPI (R0265) left open was CMPI's own
 * never-writes-back shape; these five mnemonics all DO write back,
 * but that write-back is itself a trivial composition of two already
 * independently-proven idioms (CMPI's own immediate fetch + each
 * mnemonic's own already-proven Dn,Dn register-form write-back), not
 * new architecture.
 *
 * Top-byte derivation (bits 15-8, spaced by 0x02, matching the real
 * MC68000 immediate-group opcode map exactly): ORI=0x00, ANDI=0x02,
 * SUBI=0x04, ADDI=0x06, [0x08=Bit Manipulation's own immediate forms,
 * R0254-R0257, already occupied], EORI=0x0A, [0x0C=CMPI, R0265,
 * already implemented], 0x0E reserved/unassigned on real hardware.
 * Size field `ss` (bits 7-6) and mode field (bits 5-3, fixed `000`
 * for this Release's own Dn-only scope) occupy the identical position
 * CMPI's own R0265 already established.
 *
 *   ORI.B  Dn: MASK 0xFFF8, MATCH 0x0000   ORI.W  Dn: MATCH 0x0040   ORI.L  Dn: MATCH 0x0080
 *   ANDI.B Dn: MASK 0xFFF8, MATCH 0x0200   ANDI.W Dn: MATCH 0x0240   ANDI.L Dn: MATCH 0x0280
 *   SUBI.B Dn: MASK 0xFFF8, MATCH 0x0400   SUBI.W Dn: MATCH 0x0440   SUBI.L Dn: MATCH 0x0480
 *   ADDI.B Dn: MASK 0xFFF8, MATCH 0x0600   ADDI.W Dn: MATCH 0x0640   ADDI.L Dn: MATCH 0x0680
 *   EORI.B Dn: MASK 0xFFF8, MATCH 0x0A00   EORI.W Dn: MATCH 0x0A40   EORI.L Dn: MATCH 0x0A80
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all fifteen of this
 * Release's own new MATCH values, AND the entire test tree (applying
 * the "check the whole tree, not just the predicted file" lesson
 * R0263/R0264/R0265 each established). Found ZERO existing constants,
 * handlers, or literal test opcodes in this range.
 *
 * CCR: two distinct, independently-proven formulas, neither
 * re-derived from scratch here - each verified by direct reading of
 * its own mnemonic's existing Dn,Dn register-form handler before
 * being reused:
 *   - ADDI/SUBI: N/Z/V/C computed from the full add/sub, X MIRRORS C
 *     exactly - confirmed against handle_add_l_dn_dn's/
 *     handle_sub_l_dn_dn's own formula (R0010/R0011).
 *   - ANDI/ORI/EORI: N/Z from the result, V and C UNCONDITIONALLY
 *     CLEARED, X UNTOUCHED - confirmed against handle_and_l_dn_dn's/
 *     handle_or_l_dn_dn's/handle_eor_l_dn_dn's own formula
 *     (R0016/R0017).
 *
 * Byte/word forms write back only the LOW byte/word of Dn, preserving
 * its own stale upper bits - the same two-sided partial-width idiom
 * ADD.B/W Dn,Dn (R0013) already established, reduced to a single-sided
 * case here since source and destination are the same register (Dn
 * itself) rather than two distinct registers.
 *
 * PC advancement: pc += 4 for `.B`/`.W`, pc += 6 for `.L` - identical
 * to CMPI's own already-established immediate-fetch shape.
 *
 * EORI is a GENUINELY NEW capability, not a second route to an
 * already-reachable effect - confirmed in R0265's own research: EOR's
 * own general opcode is one-directional (Dn is always the source,
 * never able to accept an immediate the way ADD's/SUB's/AND's/OR's
 * own general opcodes already do via their own immediate-mode EA
 * slot), so EORI is the FIRST way to XOR an immediate into a register
 * at all in this codebase's own history.
 *
 * New mnemonics, new files: `tests/machine/test_cpu_addi.c`,
 * `test_cpu_subi.c`, `test_cpu_andi.c`, `test_cpu_ori.c`,
 * `test_cpu_eori.c` - one file per mnemonic, matching the
 * one-file-per-mnemonic precedent test_cpu_add.c/test_cpu_sub.c/
 * test_cpu_and.c/test_cpu_or.c/test_cpu_eor.c already established
 * for their own Dn,Dn register forms (not merged into those existing
 * files, since ADDI/SUBI/ANDI/ORI/EORI are each their own genuinely
 * distinct opcode from their own mnemonic's existing Dn,Dn form,
 * mirroring CMPI's own R0265 precedent of a clearly-separated test
 * section rather than interleaving).
 *
 * No new ADR. See releases/R0266_CPU_Immediate_Register/specs/.
 */
#define AM_CPU_OPCODE_ORI_B_DN_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_B_DN_MATCH  ((uint16_t)0x0000u)
#define AM_CPU_OPCODE_ORI_W_DN_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_W_DN_MATCH  ((uint16_t)0x0040u)
#define AM_CPU_OPCODE_ORI_L_DN_MASK   ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_L_DN_MATCH  ((uint16_t)0x0080u)
#define AM_CPU_OPCODE_ANDI_B_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_B_DN_MATCH ((uint16_t)0x0200u)
#define AM_CPU_OPCODE_ANDI_W_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_W_DN_MATCH ((uint16_t)0x0240u)
#define AM_CPU_OPCODE_ANDI_L_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_L_DN_MATCH ((uint16_t)0x0280u)
#define AM_CPU_OPCODE_SUBI_B_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_B_DN_MATCH ((uint16_t)0x0400u)
#define AM_CPU_OPCODE_SUBI_W_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_W_DN_MATCH ((uint16_t)0x0440u)
#define AM_CPU_OPCODE_SUBI_L_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_L_DN_MATCH ((uint16_t)0x0480u)
#define AM_CPU_OPCODE_ADDI_B_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_B_DN_MATCH ((uint16_t)0x0600u)
#define AM_CPU_OPCODE_ADDI_W_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_W_DN_MATCH ((uint16_t)0x0640u)
#define AM_CPU_OPCODE_ADDI_L_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_L_DN_MATCH ((uint16_t)0x0680u)
#define AM_CPU_OPCODE_EORI_B_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_B_DN_MATCH ((uint16_t)0x0A00u)
#define AM_CPU_OPCODE_EORI_W_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_W_DN_MATCH ((uint16_t)0x0A40u)
#define AM_CPU_OPCODE_EORI_L_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_L_DN_MATCH ((uint16_t)0x0A80u)

/*
 * ORI #imm,CCR, ANDI #imm,CCR, EORI #imm,CCR (Motorola MC68000 Family
 * Programmer's Reference Manual): R0268. A small, self-contained
 * three-handler Release: each mnemonic's own already-established top
 * byte (ORI=0x00, ANDI=0x02, EORI=0x0A, R0266) combined with the
 * FIXED low byte `0x3C` (mode 111, reg 100 - CCR is a special fixed
 * destination, not addressed via a general `<ea>`). No size field:
 * CCR is always an 8-bit operand carried in a 16-bit immediate
 * extension word, the upper byte of which is ignored, per the
 * Motorola manual. `MASK=0xFFFF` for all three - register-field-free,
 * matching the same precedent already established for CLR's/NOT's
 * own AW/AL forms and CMPI's own AW/AL forms (R0264/R0267): there is
 * no mode/register-selecting field left in the opcode to mask out.
 *
 *   ORI  #imm,CCR: MASK 0xFFFF, MATCH 0x003C
 *   ANDI #imm,CCR: MASK 0xFFFF, MATCH 0x023C
 *   EORI #imm,CCR: MASK 0xFFFF, MATCH 0x0A3C
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree AND the entire test tree for
 * all three of this Release's own new MATCH values. Found ZERO
 * existing constants, handlers, or literal test opcodes in this
 * range.
 *
 * *** ARCHITECTURALLY DIFFERENT FROM ANDI'S/ORI'S/EORI'S OWN DN-ONLY
 * FORMS (R0266): the result BECOMES the new CCR directly - there is
 * NO "compute N/Z from a result, clear V/C unconditionally" step at
 * all. *** Confirmed against the Motorola manual: the immediate byte
 * is bitwise-combined with the CCR's own current low byte using the
 * mnemonic's own operator, and that combined byte IS the new CCR,
 * covering all five condition bits (X=0x10, N=0x08, Z=0x04, V=0x02,
 * C=0x01) directly - not derived from any other operation's own flag
 * formula. Only the LOW byte of `cpu->sr` may ever change; the upper
 * byte (Trace, Supervisor, IPL) must be preserved exactly, since this
 * codebase's own `am_cpu_t.sr` is a single `uint16_t` combining the
 * system byte and the CCR low byte, with no separate CCR field -
 * the same two-sided partial-width idiom ADD.B/W Dn,Dn (R0013) and
 * ANDI's/ORI's/EORI's own R0266 Dn-only handlers already established,
 * applied here to `cpu->sr` instead of `cpu->d[reg]`.
 *
 * The immediate-fetch idiom itself is unchanged from ANDI's/ORI's/
 * EORI's own R0266 Dn-only forms (16-bit extension word at `pc+2`,
 * low byte taken as the operand) - reused verbatim, zero adaptation
 * needed, since CCR's own operand shape is identical.
 *
 * ANDI/ORI/EORI to SR were deliberately EXCLUDED from this Release:
 * this codebase had ZERO privilege-checking/trap-on-privilege-
 * violation machinery anywhere (confirmed via grep before scoping
 * this Release) - implementing the SR forms then would have meant
 * either silently skipping privilege enforcement (an accuracy gap the
 * Manifest's own Sec 4.2/20.2 priorities argue against) or building
 * throwaway privilege-check logic ahead of the real exception
 * architecture work. Deferred together with that future work.
 *
 * *** R0282 update: that blocker is closed (R0281's own Privilege
 * Violation enforcement). See AM_CPU_OPCODE_ORI_W_SR_MASK's own doc
 * comment immediately below for the SR forms themselves. ***
 *
 * New mnemonics' own new destination surface: extends
 * `tests/machine/test_cpu_andi.c`/`test_cpu_ori.c`/`test_cpu_eori.c`
 * in place (each file's own existing Dn-only tests already cover
 * this mnemonic; the CCR form is added as its own clearly-separated
 * section per file, mirroring CMPI's own R0265 precedent).
 *
 * No new ADR. See releases/R0268_CPU_Immediate_Ccr/specs/.
 */
#define AM_CPU_OPCODE_ORI_B_CCR_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ORI_B_CCR_MATCH  ((uint16_t)0x003Cu)
#define AM_CPU_OPCODE_ANDI_B_CCR_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ANDI_B_CCR_MATCH ((uint16_t)0x023Cu)
#define AM_CPU_OPCODE_EORI_B_CCR_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_EORI_B_CCR_MATCH ((uint16_t)0x0A3Cu)

/*
 * ORI #imm,SR, ANDI #imm,SR, EORI #imm,SR (Motorola MC68000 Family
 * Programmer's Reference Manual): R0282, closing the deferral R0268's
 * own doc comment above recorded. Same fixed-destination shape as the
 * CCR forms (mode 111, reg 100, `MASK=0xFFFF` - no addressing-mode
 * dimension exists for these on real hardware, confirmed via Gate 0
 * research: SR is always a register-implicit destination, never
 * `<ea>`-addressed), differing from the CCR forms in EXACTLY one bit:
 * bit 6 (`0x0040`, the size field's high bit) is 0 for the byte-sized
 * CCR operand, 1 for the word-sized SR operand - derived by
 * cross-checking the Motorola manual's own SR encodings directly
 * against this codebase's own already-frozen CCR MATCH values
 * (`0x003C`/`0x023C`/`0x0A3C` -> `0x007C`/`0x027C`/`0x0A7C`).
 *
 *   ORI  #imm,SR: MASK 0xFFFF, MATCH 0x007C
 *   ANDI #imm,SR: MASK 0xFFFF, MATCH 0x027C
 *   EORI #imm,SR: MASK 0xFFFF, MATCH 0x0A7C
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source/test tree for all three of this
 * Release's own new MATCH values (both cases). Found ZERO existing
 * constants, handlers, or literal test opcodes in this range. No
 * adjacency hazard against the CCR forms either: both share
 * `MASK=0xFFFF` (fully exact-match, no free bits at all), so no
 * insertion order in k_opcode_table could ever let one shadow the
 * other regardless of which is checked first.
 *
 * *** UNLIKE THE CCR FORMS: the FULL 16-bit `cpu->sr` is the operand,
 * not just the low byte. *** The 16-bit immediate extension word is
 * used in its ENTIRETY (no byte-truncation, the opposite of the CCR
 * forms' own `& 0x00FFu`), bitwise-combined with the CURRENT `cpu->sr`
 * using the mnemonic's own operator, and that combined value BECOMES
 * the new `cpu->sr` directly - Trace, Supervisor, and the interrupt
 * priority mask are all live operands here, not preserved-verbatim
 * upper bits the way the CCR forms treat them. In particular,
 * `ANDI #imm,SR` executed IN Supervisor mode with an immediate whose
 * own bit 13 is clear genuinely demotes the CPU to User mode as part
 * of this single instruction's own effect - real, documented MC68000
 * behavior (the very next fetched instruction executes in User mode,
 * using `usp` via `am_cpu_get_a7`'s own existing Supervisor-bit-driven
 * alias), not a hazard requiring special-case handling: the handler
 * below simply writes all 16 bits, and every already-Supervisor-bit-
 * driven mechanism in this codebase (A7 aliasing) picks up the change
 * naturally on its own next read.
 *
 * *** PRIVILEGED: each handler calls
 * `enforce_supervisor_or_raise_privilege_violation` (R0281 - the
 * "second privileged instruction" its own doc comment anticipated, now
 * with four call sites total) as its literal FIRST statement, before
 * the immediate extension word is ever read and before `sr` is ever
 * touched - the same fault-class ordering `handle_rte` already
 * established: a violating call leaves `sr` and the extension-word
 * contents completely unread, and the pushed pc is the SR-
 * instruction's own unadvanced address (never begins executing,
 * matching ILLEGAL/RTE, not TRAP). The helper stays file-local
 * `static` in am_cpu.c rather than gaining a header declaration: every
 * one of its four callers lives in that same translation unit, so
 * promoting it to public API surface here would be speculative
 * generality with no actual external caller - it can be promoted
 * later if a caller outside am_cpu.c genuinely needs it. ***
 *
 * The immediate-fetch idiom is otherwise unchanged from the CCR
 * forms' own R0268 shape (16-bit extension word at `pc+2`, `pc += 4`)
 * - only the truncation step is removed, since the SR form keeps the
 * full word.
 *
 * No new ADR - a named, anticipated extension of ADR-0009's own
 * primitive (via R0281's own privilege-check helper), not a new
 * architectural boundary. See
 * releases/R0282_CPU_Immediate_Sr/specs/.
 */
#define AM_CPU_OPCODE_ORI_W_SR_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ORI_W_SR_MATCH  ((uint16_t)0x007Cu)
#define AM_CPU_OPCODE_ANDI_W_SR_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ANDI_W_SR_MATCH ((uint16_t)0x027Cu)
#define AM_CPU_OPCODE_EORI_W_SR_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_EORI_W_SR_MATCH ((uint16_t)0x0A7Cu)

/*
 * MOVE An,USP / MOVE USP,An (Motorola MC68000 Family Programmer's
 * Reference Manual): R0283, the smallest of the five real MC68000
 * MOVE-to/from-SR/CCR/USP forms (the other four - MOVE <ea>,CCR,
 * MOVE SR,<ea>, MOVE <ea>,SR, and MOVE SR,<ea>'s own destination
 * forms - each require general effective-address decoding this
 * codebase has never abstracted into a shared dispatcher; every
 * addressing form is its own copy-adapted handler, per the established
 * MOVEA/CLR/NOT precedent, so those four are deliberately deferred to
 * their own future Releases rather than bundled here). This pair is
 * pure register-to-register - no <ea> decoding, no extension words -
 * and is bundled together following the same "exact inverses paired
 * in one Release" precedent BSR+RTS (R0022) and ILLEGAL+RTE (R0279)
 * already established.
 *
 *   MOVE An,USP: 0100 1110 0110 0rrr   (0x4E60 + An, direction bit=0)
 *   MOVE USP,An: 0100 1110 0110 1rrr   (0x4E68 + An, direction bit=1)
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source/test tree for the full
 * `0x4E60`-`0x4E6F` range. Found ZERO existing constants, handlers, or
 * literal test opcodes in this range. Nearest neighbors: NOT.L's own
 * memory forms top out at `0x46B9` (a different top nibble entirely,
 * no risk); the fixed single-word opcodes RESET/NOP/STOP/RTE/RTS/
 * TRAPV/RTR occupy `0x4E70`-`0x4E77`, safely above this range.
 *
 * *** PRIVILEGED: both directions call
 * `enforce_supervisor_or_raise_privilege_violation` (R0281) as their
 * own literal FIRST statement - the fifth and sixth call sites for
 * that helper, still entirely within am_cpu.c, so it remains
 * file-local `static` (see R0282's own reasoning for why eager
 * promotion to a header declaration was declined). ***
 *
 * *** `usp` is referenced DIRECTLY, not through `am_cpu_get_a7`/
 * `set_a7`'s own current-mode-dependent alias: real hardware treats
 * `usp` as a distinct, explicitly-named register these instructions
 * always target regardless of the CURRENT Supervisor state (which is
 * guaranteed set at this point anyway, since the privilege check
 * already passed). The `An` side, however, DOES go through
 * `read_address_register`/`write_address_register` (R0022/R0029),
 * whose own existing `reg==7` resolution already does the right thing
 * here: since Supervisor is guaranteed set by the time this code runs,
 * `read_address_register(cpu, 7)`/`write_address_register(cpu, 7,
 * ...)` correctly resolve to `cpu->ssp` - "A7" genuinely means "the
 * current stack pointer," which while privileged IS `ssp`. No new
 * register-resolution logic was needed; the existing alias already
 * produces the correct real-hardware semantics for this specific
 * call site. ***
 *
 * `cpu->pc += 2u` only - single fixed-length opcode word, no
 * extension words of any kind (register-to-register, no immediate,
 * no <ea>).
 *
 * No new ADR - a named, anticipated extension of ADR-0009's own
 * primitive via R0281's own privilege-check helper, not a new
 * architectural boundary. See releases/R0283_CPU_Move_Usp/specs/.
 */
/*
 * LINK An,#<displacement>, UNLK An (Motorola MC68000 Family
 * Programmer's Reference Manual): R0289, the natural next step of
 * R0288's own Program Control family - JMP/JSR compute a general
 * `<ea>`, LINK/UNLK instead build/tear down a stack frame using a
 * fixed displacement, a genuinely different mechanism, deliberately
 * not bundled with JMP/JSR for that reason. Bundled with EACH OTHER
 * following the same "complementary pair in one Release" precedent
 * BSR+RTS (R0022), ILLEGAL+RTE (R0279), and JMP+JSR (R0288) already
 * established.
 *
 *   LINK An,#<displacement>: 0100 1110 0101 0rrr   (0x4E50 + An)
 *   UNLK An:                 0100 1110 0101 1rrr   (0x4E58 + An)
 *
 * Occupies the `0x4E50`-`0x4E5F` gap between TRAP's own `0x4E40`-
 * `0x4E4F` (R0280) and MOVE USP's own `0x4E60`-`0x4E6F` (R0283) -
 * genuinely untouched territory, confirmed via a proactive collision
 * grep across the entire header/source/test tree for the full
 * `0x4E50`-`0x4E5F` range BEFORE writing any code (zero hits).
 *
 * UNPRIVILEGED - unlike MOVE USP (which references `usp` DIRECTLY,
 * bypassing the current-mode alias, the specific reason it requires
 * Supervisor mode on real hardware), LINK/UNLK only ever touch
 * "the current stack" via the ordinary `am_cpu_get_a7`/`set_a7`
 * alias, the same mechanism BSR/PEA/JSR already use unprivileged.
 * Neither handler calls `enforce_supervisor_or_raise_privilege_
 * violation`.
 *
 * LINK's own four ordered steps: (1) push the CURRENT value of An
 * (captured via `read_address_register` before ANY mutation) onto
 * the current stack, exactly like PEA's own push - the real stack
 * pointer (ssp/usp) is decremented by 4 via `am_cpu_get_a7`, the push
 * address computed, then the value written; (2) on success,
 * `am_cpu_set_a7(cpu, new_a7)` COMMITS that decrement into the real
 * stack pointer - the same universal step every push instruction in
 * this codebase (BSR/PEA/JSR) already performs unconditionally,
 * regardless of which register is being linked; (3) SEPARATELY,
 * `write_address_register(cpu, reg, new_a7)` - An becomes the frame
 * pointer, aimed at its own just-pushed old value (harmlessly
 * redundant when reg==7, since it re-writes the exact value step (2)
 * already committed to the same underlying storage); (4)
 * `am_cpu_set_a7(cpu, new_a7 + displacement)` - a further, separate
 * adjustment to the real stack pointer, reserving the frame's own
 * space. *** LINK A7,#<displacement> (the frame pointer being
 * established IS A7 itself) is well-defined: steps (2) and (3) both
 * write the identical value into the identical underlying storage
 * (harmless redundancy, not a bug), and step (4) then adjusts that
 * value further by the displacement - nothing is lost, since the
 * value pushed in step (1) was captured before any mutation at all.
 * Both paths (reg==7 and reg!=7) reuse the existing accessors
 * unchanged, no new register-resolution logic needed. ***
 *
 * UNLK's own two ordered steps are the exact inverse of LINK's own
 * two register-affecting steps (not of LINK's own displacement
 * reservation - UNLK never needs to know what displacement LINK
 * used, since collapsing A7 straight to An's own current value
 * discards the entire reserved region in one step regardless of its
 * own size): (1) pop a 32-bit value from the address An currently
 * points to; (2) on success, `am_cpu_set_a7(cpu, an_value + 4u)` (the
 * stack collapses to just past the popped word) and
 * `write_address_register(cpu, reg, popped_value)` (An is restored to
 * its own exact pre-LINK value).
 *
 * *** THE FALLIBLE POP IS PERFORMED BEFORE EITHER STATE MUTATION -
 * deliberately NOT a byte-for-byte mirror of the naive "set A7 from
 * An first, then pop into An" description a first reading of "UNLK
 * inverts LINK's own steps" might suggest. *** Setting A7 from An's
 * own value FIRST and only then attempting the pop would leave A7
 * already collapsed even if the pop itself subsequently failed - a
 * genuine partial-update hazard this codebase's own universal
 * non-partial-update convention forbids. The pop is attempted from
 * `an_value` as a plain local address, with `cpu` completely
 * untouched until AFTER it succeeds; only then are A7 and An updated
 * together. The externally observable result of a SUCCESSFUL UNLK is
 * unaffected by this reordering - only the internal step order
 * relative to the fallible operation changes, the same "commit only
 * after success" discipline every fallible handler in this codebase
 * already honors.
 *
 * A proactive collision check performed BEFORE writing any code:
 * confirmed above. No new ADR - a named, anticipated extension of
 * this codebase's own established push/pop and A7-alias idioms, not
 * a new architectural boundary. See
 * releases/R0289_CPU_Program_Control_Link_Unlk/specs/.
 */
#define AM_CPU_OPCODE_LINK_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_LINK_MATCH ((uint16_t)0x4E50u)
#define AM_CPU_OPCODE_UNLK_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_UNLK_MATCH ((uint16_t)0x4E58u)

#define AM_CPU_OPCODE_MOVE_AN_USP_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_AN_USP_MATCH ((uint16_t)0x4E60u)
#define AM_CPU_OPCODE_MOVE_USP_AN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_USP_AN_MATCH ((uint16_t)0x4E68u)

/*
 * MOVE <ea>,CCR (Motorola MC68000 Family Programmer's Reference
 * Manual): R0284, the first of the three remaining MOVE-SR/CCR forms
 * R0283's own Gate 0 research ordered (MOVE <ea>,CCR first, MOVE
 * <ea>,SR second - kept adjacent so this Release's own freshly-built
 * source-<ea> pattern is reused immediately - MOVE SR,<ea> last).
 * Unprivileged: CCR is user-accessible on real hardware, confirmed
 * both by the Motorola manual and by this codebase's own already-
 * frozen R0281 doc comment, whose own complete eight-instruction
 * privileged list does not include this form.
 *
 * Fixed destination (CCR), general READ-ONLY source <ea> across ALL
 * TWELVE addressing modes (Dn, An, AI, PI, PD, DI, IX, AW, AL, PCDI,
 * PCIX, IMM) - unlike a write-only destination <ea> (CLR's own seven
 * data-alterable forms), a read-only source may legally be any
 * addressing mode, including An-direct, PC-relative, and immediate,
 * the same twelve-form set MOVEA's own R0261 source <ea> already
 * established. Base opcode `0100 0100 11 mmmrrr` = `0x44C0`, with
 * mode (bits 5-3) and register (bits 2-0) embedded directly in the
 * low 6 bits - NO free destination-register field exists in this
 * opcode at all (CCR is fixed, not opcode-selected), unlike MOVEA's
 * own shape which has a free bits-11-9 destination-An field. Each
 * form's own MATCH is therefore `0x44C0` plus the identical per-mode
 * offset ladder MOVEA's own R0261 doc comment already established
 * (AI=+0x10, PI=+0x18, PD=+0x20, DI=+0x28, IX=+0x30, AW=+0x38
 * MASK=0xFFFF, AL=+0x39 MASK=0xFFFF, PCDI=+0x3A MASK=0xFFFF,
 * PCIX=+0x3B MASK=0xFFFF, IMM=+0x3C MASK=0xFFFF), cross-checked
 * directly against MOVEA_W's own already-frozen AW/AL/PCDI/PCIX/IMM
 * MATCH values (`0x3078`/`0x3079`/`0x307A`/`0x307B`/`0x307C`) to
 * confirm the low-byte numbering matches bit-for-bit.
 *
 *   MOVE Dn,CCR:   MASK 0xFFF8, MATCH 0x44C0
 *   MOVE An,CCR:   MASK 0xFFF8, MATCH 0x44C8
 *   MOVE (An),CCR: MASK 0xFFF8, MATCH 0x44D0
 *   MOVE (An)+,CCR:MASK 0xFFF8, MATCH 0x44D8
 *   MOVE -(An),CCR:MASK 0xFFF8, MATCH 0x44E0
 *   MOVE (d16,An),CCR:      MASK 0xFFF8, MATCH 0x44E8
 *   MOVE (d8,An,Xn),CCR:    MASK 0xFFF8, MATCH 0x44F0
 *   MOVE (xxx).W,CCR:       MASK 0xFFFF, MATCH 0x44F8
 *   MOVE (xxx).L,CCR:       MASK 0xFFFF, MATCH 0x44F9
 *   MOVE (d16,PC),CCR:      MASK 0xFFFF, MATCH 0x44FA
 *   MOVE (d8,PC,Xn),CCR:    MASK 0xFFFF, MATCH 0x44FB
 *   MOVE #imm,CCR:          MASK 0xFFFF, MATCH 0x44FC
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source/test tree for all twelve of this
 * Release's own new MATCH values. Found ZERO existing constants,
 * handlers, or literal test opcodes in this range.
 *
 * The source operand is a WORD read (matching MOVEA.W's own read
 * width), but only the LOW BYTE is used - the read value REPLACES
 * CCR directly (`cpu->sr = (cpu->sr & 0xFF00u) | (value & 0x00FFu)`),
 * not combined via any bitwise operator - a straight load, distinct
 * from ANDI's/ORI's/EORI's own R0268 combine-with-current-CCR shape.
 * The upper (system) byte of `cpu->sr` is always preserved exactly,
 * the same two-sided partial-width idiom the CCR-immediate forms
 * already established.
 *
 * Each handler is a direct copy-adaptation of its own same-suffixed
 * `handle_movea_w_*` counterpart (R0261): identical addressing-mode
 * decode and extension-word/pc-advancement shape, with the "decode
 * reg_dst, write_address_register" destination step replaced by the
 * fixed low-byte-into-sr write above, and the sign-extension step
 * removed (CCR has no sign, only the low byte is ever used).
 *
 * No new ADR. See releases/R0284_CPU_Move_Ccr/specs/.
 */
#define AM_CPU_OPCODE_MOVE_CCR_DN_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_CCR_DN_MATCH   ((uint16_t)0x44C0u)
#define AM_CPU_OPCODE_MOVE_CCR_AN_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_CCR_AN_MATCH   ((uint16_t)0x44C8u)
#define AM_CPU_OPCODE_MOVE_CCR_AI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_CCR_AI_MATCH   ((uint16_t)0x44D0u)
#define AM_CPU_OPCODE_MOVE_CCR_PI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_CCR_PI_MATCH   ((uint16_t)0x44D8u)
#define AM_CPU_OPCODE_MOVE_CCR_PD_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_CCR_PD_MATCH   ((uint16_t)0x44E0u)
#define AM_CPU_OPCODE_MOVE_CCR_DI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_CCR_DI_MATCH   ((uint16_t)0x44E8u)
#define AM_CPU_OPCODE_MOVE_CCR_IX_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_CCR_IX_MATCH   ((uint16_t)0x44F0u)
#define AM_CPU_OPCODE_MOVE_CCR_AW_MASK    ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_CCR_AW_MATCH   ((uint16_t)0x44F8u)
#define AM_CPU_OPCODE_MOVE_CCR_AL_MASK    ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_CCR_AL_MATCH   ((uint16_t)0x44F9u)
#define AM_CPU_OPCODE_MOVE_CCR_PCDI_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_CCR_PCDI_MATCH ((uint16_t)0x44FAu)
#define AM_CPU_OPCODE_MOVE_CCR_PCIX_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_CCR_PCIX_MATCH ((uint16_t)0x44FBu)
#define AM_CPU_OPCODE_MOVE_CCR_IMM_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_CCR_IMM_MATCH  ((uint16_t)0x44FCu)

/*
 * MOVE <ea>,SR (Motorola MC68000 Family Programmer's Reference
 * Manual): R0285, the second of the three-Release plan R0283's own
 * Gate 0 proposed, kept directly adjacent to R0284 so the freshly-
 * built source-<ea> pattern (and the encoding-derivation-by-cross-
 * check-against-MOVEA method) are reused immediately. Base opcode
 * `0100 0110 11 mmmrrr` = `0x46C0` - identical low-6-bit mode/register
 * structure to MOVE <ea>,CCR's own `0x44C0` base (bit 9, `0x0200`, is
 * the only difference between the two base opcodes, matching the
 * real Motorola "to CCR" vs "to SR" opmode selector bit), so the same
 * per-mode offset ladder applies unchanged (AI=+0x10, PI=+0x18,
 * PD=+0x20, DI=+0x28, IX=+0x30, AW=+0x38, AL=+0x39, PCDI=+0x3A,
 * PCIX=+0x3B, IMM=+0x3C). Independently corroborated by this
 * codebase's own already-frozen CLR/NOT doc comment (R0264), which
 * explicitly names `0x46C0`-`0x46FF` as "real hardware's own
 * MOVE-to-SR/reserved territory," structurally excluded from CLR's/
 * NOT's own long-size opcode range.
 *
 *   MOVE Dn,SR:   MASK 0xFFF8, MATCH 0x46C0
 *   MOVE An,SR:   MASK 0xFFF8, MATCH 0x46C8
 *   MOVE (An),SR: MASK 0xFFF8, MATCH 0x46D0
 *   MOVE (An)+,SR:MASK 0xFFF8, MATCH 0x46D8
 *   MOVE -(An),SR:MASK 0xFFF8, MATCH 0x46E0
 *   MOVE (d16,An),SR:      MASK 0xFFF8, MATCH 0x46E8
 *   MOVE (d8,An,Xn),SR:    MASK 0xFFF8, MATCH 0x46F0
 *   MOVE (xxx).W,SR:       MASK 0xFFFF, MATCH 0x46F8
 *   MOVE (xxx).L,SR:       MASK 0xFFFF, MATCH 0x46F9
 *   MOVE (d16,PC),SR:      MASK 0xFFFF, MATCH 0x46FA
 *   MOVE (d8,PC,Xn),SR:    MASK 0xFFFF, MATCH 0x46FB
 *   MOVE #imm,SR:          MASK 0xFFFF, MATCH 0x46FC
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source/test tree for all twelve of this
 * Release's own new MATCH values. Found ZERO existing constants,
 * handlers, or literal test opcodes in this range - the only prior
 * mention of this territory anywhere in this codebase is R0264's own
 * historical doc-comment note above, not an actual opcode use.
 *
 * *** PRIVILEGED: each handler calls
 * `enforce_supervisor_or_raise_privilege_violation` (R0281) as its
 * own literal FIRST statement, before the source <ea> is decoded or
 * read at all - the seventh through eighteenth call sites for that
 * helper (twelve new callers, one per addressing form), still
 * entirely within am_cpu.c, so it remains file-local `static` per
 * R0282's own established reasoning. A violating call pushes the
 * instruction's own unadvanced address (fault-class, matching
 * ILLEGAL/RTE, not TRAP), and leaves sr and the source <ea>
 * completely unread. ***
 *
 * *** UNLIKE MOVE <ea>,CCR (R0284): the FULL 16-bit sr is the
 * destination, not just the low byte. *** The source word is read in
 * its ENTIRETY and REPLACES sr directly (`cpu->sr = value` - no
 * masking, no preserve-upper-byte step at all, since there is no
 * "upper byte to preserve" when the whole register is the
 * destination) - Trace, Supervisor, and the interrupt priority mask
 * are all live, not preserved-verbatim, the same "full sr is the
 * operand" shape ANDI's/ORI's/EORI's own R0282 SR-immediate forms
 * already established. In particular, a source value with bit 13
 * clear genuinely demotes the CPU to User mode as part of this single
 * instruction's own effect, real documented MC68000 behavior the
 * handler does not special-case, the same self-demotion consequence
 * R0282's own `ANDI #imm,SR` already demonstrated.
 *
 * Each handler is a direct copy-adaptation of its own same-suffixed
 * `handle_move_ccr_*` counterpart (R0284): identical addressing-mode
 * decode and extension-word/pc-advancement shape, with the
 * low-byte-into-sr write replaced by a full-word sr replace, and the
 * privilege check prepended as the first statement.
 *
 * No new ADR - a named, anticipated extension of ADR-0009's own
 * primitive via R0281's own helper, not a new architectural boundary.
 * See releases/R0285_CPU_Move_Sr/specs/.
 */
#define AM_CPU_OPCODE_MOVE_SR_DN_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_DN_MATCH   ((uint16_t)0x46C0u)
#define AM_CPU_OPCODE_MOVE_SR_AN_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_AN_MATCH   ((uint16_t)0x46C8u)
#define AM_CPU_OPCODE_MOVE_SR_AI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_AI_MATCH   ((uint16_t)0x46D0u)
#define AM_CPU_OPCODE_MOVE_SR_PI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_PI_MATCH   ((uint16_t)0x46D8u)
#define AM_CPU_OPCODE_MOVE_SR_PD_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_PD_MATCH   ((uint16_t)0x46E0u)
#define AM_CPU_OPCODE_MOVE_SR_DI_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_DI_MATCH   ((uint16_t)0x46E8u)
#define AM_CPU_OPCODE_MOVE_SR_IX_MASK    ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_IX_MATCH   ((uint16_t)0x46F0u)
#define AM_CPU_OPCODE_MOVE_SR_AW_MASK    ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_SR_AW_MATCH   ((uint16_t)0x46F8u)
#define AM_CPU_OPCODE_MOVE_SR_AL_MASK    ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_SR_AL_MATCH   ((uint16_t)0x46F9u)
#define AM_CPU_OPCODE_MOVE_SR_PCDI_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_SR_PCDI_MATCH ((uint16_t)0x46FAu)
#define AM_CPU_OPCODE_MOVE_SR_PCIX_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_SR_PCIX_MATCH ((uint16_t)0x46FBu)
#define AM_CPU_OPCODE_MOVE_SR_IMM_MASK   ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_SR_IMM_MATCH  ((uint16_t)0x46FCu)

/*
 * MOVE SR,<ea> (Motorola MC68000 Family Programmer's Reference
 * Manual): R0286, the third and final step of the three-Release plan
 * R0283's own Gate 0 proposed. Base opcode `0100 0000 11 mmmrrr` =
 * `0x40C0`.
 *
 * *** Encoding cross-check: the fourth slot of an already-partially-
 * confirmed four-instruction family. *** R0264's own CLR/NOT doc
 * comment already establishes this row's own four top bytes directly
 * from this codebase's own frozen constants: NEGX=0x40 (never
 * implemented), CLR=0x42, NEG=0x44 (repurposed by R0284's own
 * MOVE <ea>,CCR), NOT=0x46 (repurposed by R0285's own MOVE <ea>,SR) -
 * the real Motorola `oo` opmode field (00/01/10/11) at bits 9-8 of
 * `0100 00oo SSmmmrrr`, stepping by `0x0200` (bit 9). R0264's own
 * comment already documents the `SS=11` sub-range of EVERY one of
 * these four top bytes as reserved/repurposed real-hardware
 * territory - R0284 confirmed the `0x44` slot, R0285 confirmed the
 * `0x46` slot, and by the identical pattern the `0x40` slot (NEGX's
 * own `SS=11` territory) is `MOVE SR,<ea>` - the fourth and final
 * member of this same four-slot family, completing the set R0284/
 * R0285 already partially confirmed.
 *
 * DESTINATION set: 8 forms (Dn plus the seven data-alterable memory
 * forms: AI, PI, PD, DI, IX, AW, AL) - NOT the twelve-form read-only
 * source set MOVE <ea>,CCR/MOVE <ea>,SR used, since this instruction
 * WRITES to <ea>. Direct structural copy of CLR's own already-frozen
 * R0264 destination set and mode-offset ladder (AI=+0x10, PI=+0x18,
 * PD=+0x20, DI=+0x28, IX=+0x30, AW=+0x38 MASK=0xFFFF, AL=+0x39
 * MASK=0xFFFF), applied to this Release's own `0x40C0` base. An-direct
 * is excluded (An can never be a data destination on the MC68000 for
 * a plain data-alterable <ea> field - this is not a MOVEA-shaped
 * opcode); immediate/PC-relative are trivially excluded (never legal
 * write destinations for any instruction).
 *
 *   MOVE SR,Dn:        MASK 0xFFF8, MATCH 0x40C0
 *   MOVE SR,(An):      MASK 0xFFF8, MATCH 0x40D0
 *   MOVE SR,(An)+:     MASK 0xFFF8, MATCH 0x40D8
 *   MOVE SR,-(An):     MASK 0xFFF8, MATCH 0x40E0
 *   MOVE SR,(d16,An):  MASK 0xFFF8, MATCH 0x40E8
 *   MOVE SR,(d8,An,Xn):MASK 0xFFF8, MATCH 0x40F0
 *   MOVE SR,(xxx).W:   MASK 0xFFFF, MATCH 0x40F8
 *   MOVE SR,(xxx).L:   MASK 0xFFFF, MATCH 0x40F9
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source/test tree for the full
 * `0x40C0`-`0x40FF` range. Found ZERO existing constants, handlers,
 * or literal test opcodes in this range. CLR's own top bytes are
 * exactly `0x42`/`0x46` (confirmed via its own already-frozen
 * constants) - `0x40` is not used by CLR at any size; no NEGX
 * implementation exists in this codebase at all.
 *
 * *** UNPRIVILEGED, confirmed against this codebase's own already-
 * frozen complete eight-instruction privileged list (R0281's own doc
 * comment: RTE, MOVE to SR, ANDI/ORI/EORI #imm,SR, RESET-as-
 * instruction, STOP, MOVE USP) - "MOVE from SR" (this instruction) is
 * conspicuously absent from that list, the same "MOVE <ea>,CCR is
 * absent, therefore unprivileged" check R0284's own doc comment
 * already performed. On real MC68000 hardware this only becomes
 * privileged starting with the MC68010 - out of scope, this project
 * targets base MC68000 (Manifest Sec 4.3.1). No privilege-check call
 * of any kind in any of these eight handlers. ***
 *
 * Writes the FULL 16-bit `cpu->sr` to the destination (Trace/
 * Supervisor/IPL included, not masked) - the mirror image of
 * MOVE <ea>,SR's own full-word read, in the opposite direction. For
 * the Dn destination specifically: the two-sided partial-width write
 * idiom ADD.B/W Dn,Dn (R0013) already established - only the low 16
 * bits of the 32-bit Dn register are replaced, the upper 16 bits
 * preserved exactly.
 *
 * *** Condition Codes: NOT AFFECTED. *** Confirmed against the
 * Motorola manual directly - the same "no flags at all" posture
 * MOVEA's own R0261 doc comment already established for its own
 * register-to-register data transfer. N/Z/V/C/X are all left exactly
 * as they were.
 *
 * *** ARCHITECTURAL DECISION: memory-destination forms are a CLEAN
 * WRITE, with NO discarded read-before-write - deliberately NOT
 * mirroring CLR's own R0264 quirk. *** CLR's own discarded read
 * exists because CLR shares its own read-modify-write microcode
 * pathway with NEGX/NEG/NOT (all three of which functionally NEED to
 * read the destination to compute their own result; CLR alone
 * discards the read because its own result happens to be a
 * data-independent constant) - all four of which occupy the SAME
 * Motorola opcode row this Release's own `SS=11` slot also lives in.
 * `SS=11` is precisely the escape hatch Motorola used to route the
 * decoder to a COMPLETELY DIFFERENT instruction with its own
 * dedicated data-transfer sequencer entry point - the opcode-row
 * sharing with NEGX/CLR/NEG/NOT is an encoding-space efficiency
 * artifact of the instruction map, not a shared execution pathway.
 * MOVE-class instructions (ordinary MOVE, MOVEA, and this entire
 * SR/CCR/USP transfer family) are architecturally a single
 * read-then-single-write data path, categorically distinct from the
 * unary ALU/read-modify-write group CLR belongs to - this
 * instruction's own destination write value (`cpu->sr`) does not
 * depend on any read of the destination in any way, unlike CLR's own
 * shared pathway. No documented erratum analogous to CLR's own is
 * known to attach to any MOVE-SR/CCR/USP-class instruction. This
 * reasoning is recorded explicitly, per this project's own R0264
 * precedent of stating an architectural decision's own reasoning
 * openly rather than silently picking a side, so a future Release can
 * challenge it directly if better evidence surfaces.
 *
 * Handler naming disambiguates direction explicitly
 * (`handle_move_sr_dest_*`, not `handle_move_sr_*`) since R0285's own
 * `handle_move_sr_dn`/`_an`/`_ai`/etc. already exist for the SOURCE
 * direction (MOVE Dn,SR etc.) - reusing the same suffix pattern for
 * this Release's own DESTINATION direction would silently collide.
 *
 * No new ADR - a named, anticipated extension of the same MOVE-SR/
 * CCR/USP family ADR-0009 already covers, per R0284's/R0285's own
 * precedent. See releases/R0286_CPU_Move_Sr_Destination/specs/.
 */
#define AM_CPU_OPCODE_MOVE_SR_DEST_DN_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_DN_MATCH ((uint16_t)0x40C0u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_AI_MATCH ((uint16_t)0x40D0u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_PI_MATCH ((uint16_t)0x40D8u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_PD_MATCH ((uint16_t)0x40E0u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_DI_MATCH ((uint16_t)0x40E8u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_IX_MATCH ((uint16_t)0x40F0u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_SR_DEST_AW_MATCH ((uint16_t)0x40F8u)
#define AM_CPU_OPCODE_MOVE_SR_DEST_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_MOVE_SR_DEST_AL_MATCH ((uint16_t)0x40F9u)

/*
 * ORI.B/.W/.L #imm,<ea> - Memory addressing forms (Motorola MC68000
 * Family Programmer's Reference Manual): R0272. Closes ORI's own
 * memory-destination gap the same way R0269/R0270/R0271 closed it for
 * ADDI/SUBI/ANDI - all seven data-alterable forms, all three sizes,
 * reusing MOVEA's own `+0x008`-per-mode offset ladder (R0261) applied
 * to ORI's own Dn-form base match values (`0x0000`/`0x0040`/`0x0080`):
 *
 *   ORI.B (An): MASK 0xFFF8, MATCH 0x0010   (remaining six forms per
 *   size follow the identical ladder ADDI's own R0269 comment already
 *   states in full: PI +0x08, PD +0x10, DI +0x18, IX +0x20, AW +0x28
 *   (MASK 0xFFFF), AL +0x29 (MASK 0xFFFF), relative to the AI form).
 *
 * Collision check against ORI's own already-frozen CCR form
 * (`0x003C`, R0268): that form occupies register field `100` at mode
 * `111`; this Release's own AW/AL forms occupy register fields
 * `000`/`001` at the same mode (`0x0038`/`0x0039`) - fully distinct,
 * confirmed by direct bit-level inspection, the same check ANDI's own
 * R0271 performed against its own CCR form.
 *
 * *** LIKE ADDI's, SUBI's, AND ANDI's OWN MEMORY FORMS (R0269/R0270/
 * R0271) AND UNLIKE CMPI's OWN MEMORY FORMS (R0267), ORI's own memory
 * forms GENUINELY WRITE BACK. *** A true read-modify-write: read the
 * destination, OR the immediate into it, write the result back to the
 * SAME address. The extension-word ordering R0267 proved carries over
 * unchanged.
 *
 * CCR: identical to ORI's own Dn-only forms (R0266) and to ANDI's own
 * memory-form shape (R0271) - N/Z from the result, V/C UNCONDITIONALLY
 * CLEARED, X UNTOUCHED. Reused verbatim from handle_ori_{b,w,l}_dn's
 * own formula; only the destination changed from a register to a
 * memory location.
 *
 * PC advancement, per form: identical to ADDI's/SUBI's/ANDI's own
 * R0269/R0270/R0271 shape (opcode word + immediate width + ea
 * extension width).
 *
 * EORI's own memory forms are deliberately NOT batched into this
 * Release, kept as its own immediately-following Release to preserve
 * the established single-mechanism-per-release audit trail.
 *
 * New mnemonic's own new destination surface: extends
 * `tests/machine/test_cpu_ori.c` in place (the existing Dn-only and
 * CCR tests already cover this mnemonic; the memory forms are added
 * as their own clearly-separated section, mirroring ANDI's own R0271
 * precedent).
 *
 * No new ADR. See releases/R0272_CPU_Ori_Address/specs/.
 */
#define AM_CPU_OPCODE_ORI_B_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_B_AI_MATCH ((uint16_t)0x0010u)
#define AM_CPU_OPCODE_ORI_B_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_B_PI_MATCH ((uint16_t)0x0018u)
#define AM_CPU_OPCODE_ORI_B_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_B_PD_MATCH ((uint16_t)0x0020u)
#define AM_CPU_OPCODE_ORI_B_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_B_DI_MATCH ((uint16_t)0x0028u)
#define AM_CPU_OPCODE_ORI_B_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_B_IX_MATCH ((uint16_t)0x0030u)
#define AM_CPU_OPCODE_ORI_B_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ORI_B_AW_MATCH ((uint16_t)0x0038u)
#define AM_CPU_OPCODE_ORI_B_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ORI_B_AL_MATCH ((uint16_t)0x0039u)
#define AM_CPU_OPCODE_ORI_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_W_AI_MATCH ((uint16_t)0x0050u)
#define AM_CPU_OPCODE_ORI_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_W_PI_MATCH ((uint16_t)0x0058u)
#define AM_CPU_OPCODE_ORI_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_W_PD_MATCH ((uint16_t)0x0060u)
#define AM_CPU_OPCODE_ORI_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_W_DI_MATCH ((uint16_t)0x0068u)
#define AM_CPU_OPCODE_ORI_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_W_IX_MATCH ((uint16_t)0x0070u)
#define AM_CPU_OPCODE_ORI_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ORI_W_AW_MATCH ((uint16_t)0x0078u)
#define AM_CPU_OPCODE_ORI_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ORI_W_AL_MATCH ((uint16_t)0x0079u)
#define AM_CPU_OPCODE_ORI_L_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_L_AI_MATCH ((uint16_t)0x0090u)
#define AM_CPU_OPCODE_ORI_L_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_L_PI_MATCH ((uint16_t)0x0098u)
#define AM_CPU_OPCODE_ORI_L_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_L_PD_MATCH ((uint16_t)0x00A0u)
#define AM_CPU_OPCODE_ORI_L_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_L_DI_MATCH ((uint16_t)0x00A8u)
#define AM_CPU_OPCODE_ORI_L_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ORI_L_IX_MATCH ((uint16_t)0x00B0u)
#define AM_CPU_OPCODE_ORI_L_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ORI_L_AW_MATCH ((uint16_t)0x00B8u)
#define AM_CPU_OPCODE_ORI_L_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ORI_L_AL_MATCH ((uint16_t)0x00B9u)

/*
 * ANDI.B/.W/.L #imm,<ea> - Memory addressing forms (Motorola MC68000
 * Family Programmer's Reference Manual): R0271. Closes ANDI's own
 * memory-destination gap the same way R0269/R0270 closed it for
 * ADDI/SUBI - all seven data-alterable forms, all three sizes,
 * reusing MOVEA's own `+0x008`-per-mode offset ladder (R0261) applied
 * to ANDI's own Dn-form base match values
 * (`0x0200`/`0x0240`/`0x0280`):
 *
 *   ANDI.B (An): MASK 0xFFF8, MATCH 0x0210   (remaining six forms per
 *   size follow the identical ladder ADDI's own R0269 comment already
 *   states in full: PI +0x08, PD +0x10, DI +0x18, IX +0x20, AW +0x28
 *   (MASK 0xFFFF), AL +0x29 (MASK 0xFFFF), relative to the AI form).
 *
 * *** LIKE ADDI's AND SUBI's OWN MEMORY FORMS (R0269/R0270) AND
 * UNLIKE CMPI's OWN MEMORY FORMS (R0267), ANDI's own memory forms
 * GENUINELY WRITE BACK. *** A true read-modify-write: read the
 * destination, AND the immediate into it, write the result back to
 * the SAME address - the identical shape AND's own memory-destination
 * forms already establish for a second register, just with an
 * immediate operand instead. The extension-word ordering R0267 proved
 * (immediate fetched FIRST, right after the opcode word, with any ea
 * extension word following it) carries over unchanged, exactly as it
 * did for ADDI's own R0269 and SUBI's own R0270 forms.
 *
 * CCR: identical to ANDI's own Dn-only forms (R0266) - N/Z from the
 * result, V/C UNCONDITIONALLY CLEARED, X UNTOUCHED - a strictly
 * SIMPLER shape than ADDI's/SUBI's own X-mirrors-C formula, since
 * there is no carry/overflow arithmetic at all for a pure bitwise
 * operation. Reused verbatim from handle_andi_{b,w,l}_dn's own
 * formula; only the destination changed from a register to a memory
 * location.
 *
 * PC advancement, per form: identical to ADDI's/SUBI's own R0269/
 * R0270 shape (opcode word + immediate width + ea extension width) -
 * AI/PI/PD have no ea extension word (`pc += 4` for `.B`/`.W`,
 * `pc += 6` for `.L`); DI/IX/AW have exactly one 16-bit ea extension
 * word (`pc += 6` for `.B`/`.W`, `pc += 8` for `.L`); AL has a 32-bit
 * ea extension (`pc += 8` for `.B`/`.W`, `pc += 10` for `.L`).
 *
 * ORI's and EORI's own memory forms are deliberately NOT batched into
 * this Release, despite sharing an identical shape modulo the bitwise
 * operator - kept as their own immediately-following Releases to
 * preserve the established single-mechanism-per-release audit trail,
 * the same reasoning that kept ADDI and SUBI as separate Releases
 * despite their own shared shape.
 *
 * New mnemonic's own new destination surface: extends
 * `tests/machine/test_cpu_andi.c` in place (the existing Dn-only and
 * CCR tests already cover this mnemonic; the memory forms are added
 * as their own clearly-separated section, mirroring ADDI's own R0269
 * and SUBI's own R0270 precedent).
 *
 * No new ADR. See releases/R0271_CPU_Andi_Address/specs/.
 */
#define AM_CPU_OPCODE_ANDI_B_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_B_AI_MATCH ((uint16_t)0x0210u)
#define AM_CPU_OPCODE_ANDI_B_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_B_PI_MATCH ((uint16_t)0x0218u)
#define AM_CPU_OPCODE_ANDI_B_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_B_PD_MATCH ((uint16_t)0x0220u)
#define AM_CPU_OPCODE_ANDI_B_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_B_DI_MATCH ((uint16_t)0x0228u)
#define AM_CPU_OPCODE_ANDI_B_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_B_IX_MATCH ((uint16_t)0x0230u)
#define AM_CPU_OPCODE_ANDI_B_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ANDI_B_AW_MATCH ((uint16_t)0x0238u)
#define AM_CPU_OPCODE_ANDI_B_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ANDI_B_AL_MATCH ((uint16_t)0x0239u)
#define AM_CPU_OPCODE_ANDI_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_W_AI_MATCH ((uint16_t)0x0250u)
#define AM_CPU_OPCODE_ANDI_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_W_PI_MATCH ((uint16_t)0x0258u)
#define AM_CPU_OPCODE_ANDI_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_W_PD_MATCH ((uint16_t)0x0260u)
#define AM_CPU_OPCODE_ANDI_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_W_DI_MATCH ((uint16_t)0x0268u)
#define AM_CPU_OPCODE_ANDI_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_W_IX_MATCH ((uint16_t)0x0270u)
#define AM_CPU_OPCODE_ANDI_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ANDI_W_AW_MATCH ((uint16_t)0x0278u)
#define AM_CPU_OPCODE_ANDI_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ANDI_W_AL_MATCH ((uint16_t)0x0279u)
#define AM_CPU_OPCODE_ANDI_L_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_L_AI_MATCH ((uint16_t)0x0290u)
#define AM_CPU_OPCODE_ANDI_L_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_L_PI_MATCH ((uint16_t)0x0298u)
#define AM_CPU_OPCODE_ANDI_L_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_L_PD_MATCH ((uint16_t)0x02A0u)
#define AM_CPU_OPCODE_ANDI_L_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_L_DI_MATCH ((uint16_t)0x02A8u)
#define AM_CPU_OPCODE_ANDI_L_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ANDI_L_IX_MATCH ((uint16_t)0x02B0u)
#define AM_CPU_OPCODE_ANDI_L_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ANDI_L_AW_MATCH ((uint16_t)0x02B8u)
#define AM_CPU_OPCODE_ANDI_L_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ANDI_L_AL_MATCH ((uint16_t)0x02B9u)

/*
 * SUBI.B/.W/.L #imm,<ea> - Memory addressing forms (Motorola MC68000
 * Family Programmer's Reference Manual): R0270. Closes SUBI's own
 * memory-destination gap the same way R0269 closed it for ADDI (and
 * R0267 closed it for CMPI) - all seven data-alterable forms, all
 * three sizes, reusing MOVEA's own `+0x008`-per-mode offset ladder
 * (R0261) applied to SUBI's own Dn-form base match values
 * (`0x0400`/`0x0440`/`0x0480`):
 *
 *   SUBI.B (An): MASK 0xFFF8, MATCH 0x0410   (remaining six forms per
 *   size follow the identical ladder ADDI's own R0269 comment already
 *   states in full: PI +0x08, PD +0x10, DI +0x18, IX +0x20, AW +0x28
 *   (MASK 0xFFFF), AL +0x29 (MASK 0xFFFF), relative to the AI form).
 *
 * *** LIKE ADDI's OWN MEMORY FORMS (R0269) AND UNLIKE CMPI's OWN
 * MEMORY FORMS (R0267), SUBI's own memory forms GENUINELY WRITE
 * BACK. *** A true read-modify-write: read the destination, subtract
 * the immediate, write the result back to the SAME address - the
 * identical shape SUB's own memory-destination forms (R0059-era)
 * already established, just with an immediate operand instead of a
 * second register. The extension-word ordering R0267 proved
 * (immediate fetched FIRST, right after the opcode word, with any ea
 * extension word following it) carries over unchanged, exactly as it
 * did for ADDI's own R0269 forms.
 *
 * CCR: identical to SUBI's own Dn-only forms (R0266) - N/Z/V/C from
 * the full subtract, X MIRRORS C exactly. Reused verbatim from
 * handle_subi_{b,w,l}_dn's own formula (`is_borrow = a < b`, overflow
 * via `(a ^ b) & (a ^ result)` with no inversion - the mirror image of
 * ADDI's own addition-shaped `~(a ^ b) & (a ^ result)` formula); only
 * the destination changed from a register to a memory location.
 *
 * PC advancement, per form: identical to ADDI's own R0269 shape
 * (opcode word + immediate width + ea extension width) - AI/PI/PD
 * have no ea extension word (`pc += 4` for `.B`/`.W`, `pc += 6` for
 * `.L`); DI/IX/AW have exactly one 16-bit ea extension word (`pc += 6`
 * for `.B`/`.W`, `pc += 8` for `.L`); AL has a 32-bit ea extension
 * (`pc += 8` for `.B`/`.W`, `pc += 10` for `.L`).
 *
 * ANDI/ORI/EORI's own memory forms remain the next natural candidate
 * after this Release - a simpler CCR shape than ADDI's/SUBI's own
 * X-mirrors-C formula (no carry/overflow arithmetic to re-verify), per
 * this Release's own Release Document Section 15.
 *
 * New mnemonic's own new destination surface: extends
 * `tests/machine/test_cpu_subi.c` in place (the existing Dn-only tests
 * already cover this mnemonic; the memory forms are added as their
 * own clearly-separated section, mirroring ADDI's own R0269 and
 * CMPI's own R0267 precedent).
 *
 * No new ADR. See releases/R0270_CPU_Subi_Address/specs/.
 */
#define AM_CPU_OPCODE_SUBI_B_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_B_AI_MATCH ((uint16_t)0x0410u)
#define AM_CPU_OPCODE_SUBI_B_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_B_PI_MATCH ((uint16_t)0x0418u)
#define AM_CPU_OPCODE_SUBI_B_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_B_PD_MATCH ((uint16_t)0x0420u)
#define AM_CPU_OPCODE_SUBI_B_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_B_DI_MATCH ((uint16_t)0x0428u)
#define AM_CPU_OPCODE_SUBI_B_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_B_IX_MATCH ((uint16_t)0x0430u)
#define AM_CPU_OPCODE_SUBI_B_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_SUBI_B_AW_MATCH ((uint16_t)0x0438u)
#define AM_CPU_OPCODE_SUBI_B_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_SUBI_B_AL_MATCH ((uint16_t)0x0439u)
#define AM_CPU_OPCODE_SUBI_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_W_AI_MATCH ((uint16_t)0x0450u)
#define AM_CPU_OPCODE_SUBI_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_W_PI_MATCH ((uint16_t)0x0458u)
#define AM_CPU_OPCODE_SUBI_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_W_PD_MATCH ((uint16_t)0x0460u)
#define AM_CPU_OPCODE_SUBI_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_W_DI_MATCH ((uint16_t)0x0468u)
#define AM_CPU_OPCODE_SUBI_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_W_IX_MATCH ((uint16_t)0x0470u)
#define AM_CPU_OPCODE_SUBI_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_SUBI_W_AW_MATCH ((uint16_t)0x0478u)
#define AM_CPU_OPCODE_SUBI_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_SUBI_W_AL_MATCH ((uint16_t)0x0479u)
#define AM_CPU_OPCODE_SUBI_L_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_L_AI_MATCH ((uint16_t)0x0490u)
#define AM_CPU_OPCODE_SUBI_L_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_L_PI_MATCH ((uint16_t)0x0498u)
#define AM_CPU_OPCODE_SUBI_L_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_L_PD_MATCH ((uint16_t)0x04A0u)
#define AM_CPU_OPCODE_SUBI_L_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_L_DI_MATCH ((uint16_t)0x04A8u)
#define AM_CPU_OPCODE_SUBI_L_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SUBI_L_IX_MATCH ((uint16_t)0x04B0u)
#define AM_CPU_OPCODE_SUBI_L_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_SUBI_L_AW_MATCH ((uint16_t)0x04B8u)
#define AM_CPU_OPCODE_SUBI_L_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_SUBI_L_AL_MATCH ((uint16_t)0x04B9u)

/*
 * ADDI.B/.W/.L #imm,<ea> - Memory addressing forms (Motorola MC68000
 * Family Programmer's Reference Manual): R0269. Closes ADDI's own
 * Dn-only gap (R0266) across the same seven data-alterable forms
 * CLR's/NOT's own R0264 and CMPI's own R0267 already proved: (An),
 * (An)+, -(An), (d16,An), (d8,An,Xn), (xxx).W, (xxx).L. Reuses the
 * SAME +0x008-per-mode offset ladder R0261's own MOVEA first
 * established, applied to ADDI's own Dn-form base match values
 * (`0x0600`/`0x0640`/`0x0680`).
 *
 *   ADDI.B (An): MASK 0xFFF8, MATCH 0x0610   (remaining six forms per
 *   size use the offset ladder: AI=+0x10, PI=+0x18, PD=+0x20,
 *   DI=+0x28, IX=+0x30, then mode=111: AW=+0x38, AL=+0x39;
 *   MASK=0xFFFF for AW/AL, matching CLR's/NOT's own R0264 and CMPI's
 *   own R0267 precedent)
 *
 * A proactive collision check performed BEFORE writing any code:
 * `grep`'d the entire header/source tree for all twenty-one of this
 * Release's own new MATCH values. Found ZERO existing constants or
 * handlers in this range.
 *
 * *** UNLIKE CMPI's OWN MEMORY FORMS (R0267), ADDI's own memory
 * forms GENUINELY WRITE BACK. *** This is a true read-modify-write:
 * read the destination, add the immediate, write the result back to
 * the SAME address - the identical shape ADD's own memory-destination
 * forms (R0059-era, e.g. `handle_add_l_dn_ai`) already established,
 * just with an immediate operand instead of a second register. The
 * extension-word ordering R0267 already proved (immediate fetched
 * FIRST, right after the opcode word, with any ea extension word
 * following it) carries over unchanged - confirmed, not re-derived
 * from scratch, since the ordering is a property of the opcode format
 * itself, not of any specific mnemonic's own compute step.
 *
 * CCR: identical to ADDI's own Dn-only forms (R0266) - N/Z/V/C from
 * the full add, X MIRRORS C exactly. Reused verbatim from
 * handle_addi_{b,w,l}_dn's own formula; only the destination changed
 * from a register to a memory location.
 *
 * PC advancement, per form (opcode word + immediate width + ea
 * extension width): AI/PI/PD have no ea extension word (`pc += 4` for
 * `.B`/`.W`, `pc += 6` for `.L`); DI/IX/AW have exactly one 16-bit ea
 * extension word (`pc += 6` for `.B`/`.W`, `pc += 8` for `.L`); AL has
 * a 32-bit ea extension (`pc += 8` for `.B`/`.W`, `pc += 10` for
 * `.L`).
 *
 * SUBI's own memory forms are deliberately NOT batched into this
 * Release, despite sharing an identical shape modulo the operator -
 * kept as its own immediately-following Release to preserve a clean
 * single-mechanism-per-release audit trail, since ADDI's own memory
 * forms are already the largest write-back Release attempted so far
 * (21 handlers, double CMPI's own read-only precedent).
 *
 * New mnemonic's own new destination surface: extends
 * `tests/machine/test_cpu_addi.c` in place (the existing Dn-only
 * tests already cover this mnemonic; the memory forms are added as
 * their own clearly-separated section, mirroring CMPI's own R0267
 * precedent).
 *
 * No new ADR. See releases/R0269_CPU_Addi_Address/specs/.
 */
#define AM_CPU_OPCODE_ADDI_B_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_B_AI_MATCH ((uint16_t)0x0610u)
#define AM_CPU_OPCODE_ADDI_B_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_B_PI_MATCH ((uint16_t)0x0618u)
#define AM_CPU_OPCODE_ADDI_B_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_B_PD_MATCH ((uint16_t)0x0620u)
#define AM_CPU_OPCODE_ADDI_B_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_B_DI_MATCH ((uint16_t)0x0628u)
#define AM_CPU_OPCODE_ADDI_B_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_B_IX_MATCH ((uint16_t)0x0630u)
#define AM_CPU_OPCODE_ADDI_B_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ADDI_B_AW_MATCH ((uint16_t)0x0638u)
#define AM_CPU_OPCODE_ADDI_B_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ADDI_B_AL_MATCH ((uint16_t)0x0639u)
#define AM_CPU_OPCODE_ADDI_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_W_AI_MATCH ((uint16_t)0x0650u)
#define AM_CPU_OPCODE_ADDI_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_W_PI_MATCH ((uint16_t)0x0658u)
#define AM_CPU_OPCODE_ADDI_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_W_PD_MATCH ((uint16_t)0x0660u)
#define AM_CPU_OPCODE_ADDI_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_W_DI_MATCH ((uint16_t)0x0668u)
#define AM_CPU_OPCODE_ADDI_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_W_IX_MATCH ((uint16_t)0x0670u)
#define AM_CPU_OPCODE_ADDI_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ADDI_W_AW_MATCH ((uint16_t)0x0678u)
#define AM_CPU_OPCODE_ADDI_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ADDI_W_AL_MATCH ((uint16_t)0x0679u)
#define AM_CPU_OPCODE_ADDI_L_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_L_AI_MATCH ((uint16_t)0x0690u)
#define AM_CPU_OPCODE_ADDI_L_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_L_PI_MATCH ((uint16_t)0x0698u)
#define AM_CPU_OPCODE_ADDI_L_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_L_PD_MATCH ((uint16_t)0x06A0u)
#define AM_CPU_OPCODE_ADDI_L_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_L_DI_MATCH ((uint16_t)0x06A8u)
#define AM_CPU_OPCODE_ADDI_L_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ADDI_L_IX_MATCH ((uint16_t)0x06B0u)
#define AM_CPU_OPCODE_ADDI_L_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ADDI_L_AW_MATCH ((uint16_t)0x06B8u)
#define AM_CPU_OPCODE_ADDI_L_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ADDI_L_AL_MATCH ((uint16_t)0x06B9u)

/*
 * EORI.B/.W/.L #imm,<ea> - Memory addressing forms (Motorola MC68000
 * Family Programmer's Reference Manual): R0273. Closes EORI's own
 * memory-destination gap the same way R0269/R0270/R0271/R0272 closed
 * it for ADDI/SUBI/ANDI/ORI - all seven data-alterable forms, all
 * three sizes, reusing MOVEA's own `+0x008`-per-mode offset ladder
 * (R0261) applied to EORI's own Dn-form base match values
 * (`0x0A00`/`0x0A40`/`0x0A80`):
 *
 *   EORI.B (An): MASK 0xFFF8, MATCH 0x0A10   (remaining six forms per
 *   size follow the identical ladder ADDI's own R0269 comment already
 *   states in full: PI +0x08, PD +0x10, DI +0x18, IX +0x20, AW +0x28
 *   (MASK 0xFFFF), AL +0x29 (MASK 0xFFFF), relative to the AI form).
 *
 * Collision check against EORI's own already-frozen CCR form
 * (`0x0A3C`, R0268): that form occupies register field `100` at mode
 * `111`; this Release's own AW/AL forms occupy register fields
 * `000`/`001` at the same mode (`0x0A38`/`0x0A39`) - fully distinct,
 * confirmed by direct bit-level inspection, the same check ANDI's own
 * R0271 and ORI's own R0272 each performed against their own CCR
 * forms.
 *
 * *** LIKE ADDI's, SUBI's, ANDI's, AND ORI's OWN MEMORY FORMS
 * (R0269-R0272) AND UNLIKE CMPI's OWN MEMORY FORMS (R0267), EORI's
 * own memory forms GENUINELY WRITE BACK. *** A true read-modify-
 * write: read the destination, XOR the immediate into it, write the
 * result back to the SAME address. The extension-word ordering R0267
 * proved carries over unchanged.
 *
 * CCR: identical to EORI's own Dn-only forms (R0266) and to ANDI's/
 * ORI's own memory-form shape (R0271/R0272) - N/Z from the result,
 * V/C UNCONDITIONALLY CLEARED, X UNTOUCHED. Reused verbatim from
 * handle_eori_{b,w,l}_dn's own formula; only the destination changed
 * from a register to a memory location.
 *
 * PC advancement, per form: identical to ADDI's/SUBI's/ANDI's/ORI's
 * own R0269-R0272 shape.
 *
 * This Release closes the entire five-mnemonic immediate memory-form
 * effort ADDI/SUBI/ANDI/ORI/EORI first opened at R0269 - EORI is the
 * fifth and final mnemonic in this family to reach full addressing-
 * mode parity with its own Dn-only forms.
 *
 * New mnemonic's own new destination surface: extends
 * `tests/machine/test_cpu_eori.c` in place (the existing Dn-only and
 * CCR tests already cover this mnemonic; the memory forms are added
 * as their own clearly-separated section, mirroring ORI's own R0272
 * precedent).
 *
 * No new ADR. See releases/R0273_CPU_Eori_Address/specs/.
 */
#define AM_CPU_OPCODE_EORI_B_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_B_AI_MATCH ((uint16_t)0x0A10u)
#define AM_CPU_OPCODE_EORI_B_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_B_PI_MATCH ((uint16_t)0x0A18u)
#define AM_CPU_OPCODE_EORI_B_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_B_PD_MATCH ((uint16_t)0x0A20u)
#define AM_CPU_OPCODE_EORI_B_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_B_DI_MATCH ((uint16_t)0x0A28u)
#define AM_CPU_OPCODE_EORI_B_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_B_IX_MATCH ((uint16_t)0x0A30u)
#define AM_CPU_OPCODE_EORI_B_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_EORI_B_AW_MATCH ((uint16_t)0x0A38u)
#define AM_CPU_OPCODE_EORI_B_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_EORI_B_AL_MATCH ((uint16_t)0x0A39u)
#define AM_CPU_OPCODE_EORI_W_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_W_AI_MATCH ((uint16_t)0x0A50u)
#define AM_CPU_OPCODE_EORI_W_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_W_PI_MATCH ((uint16_t)0x0A58u)
#define AM_CPU_OPCODE_EORI_W_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_W_PD_MATCH ((uint16_t)0x0A60u)
#define AM_CPU_OPCODE_EORI_W_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_W_DI_MATCH ((uint16_t)0x0A68u)
#define AM_CPU_OPCODE_EORI_W_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_W_IX_MATCH ((uint16_t)0x0A70u)
#define AM_CPU_OPCODE_EORI_W_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_EORI_W_AW_MATCH ((uint16_t)0x0A78u)
#define AM_CPU_OPCODE_EORI_W_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_EORI_W_AL_MATCH ((uint16_t)0x0A79u)
#define AM_CPU_OPCODE_EORI_L_AI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_L_AI_MATCH ((uint16_t)0x0A90u)
#define AM_CPU_OPCODE_EORI_L_PI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_L_PI_MATCH ((uint16_t)0x0A98u)
#define AM_CPU_OPCODE_EORI_L_PD_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_L_PD_MATCH ((uint16_t)0x0AA0u)
#define AM_CPU_OPCODE_EORI_L_DI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_L_DI_MATCH ((uint16_t)0x0AA8u)
#define AM_CPU_OPCODE_EORI_L_IX_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_EORI_L_IX_MATCH ((uint16_t)0x0AB0u)
#define AM_CPU_OPCODE_EORI_L_AW_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_EORI_L_AW_MATCH ((uint16_t)0x0AB8u)
#define AM_CPU_OPCODE_EORI_L_AL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_EORI_L_AL_MATCH ((uint16_t)0x0AB9u)

/*
 * BRA (Branch Always) (Motorola MC68000 Family Programmer's Reference
 * Manual): the CPU Architecture milestone's first Program Control
 * instruction, and the first genuinely new *mechanism* since EOR's
 * own role reversal (R0017) - PC-relative branching. Every prior
 * instruction (R0004-R0019) advances pc by exactly a fixed 2 (the
 * opcode word's own width, no extension words). BRA is the first
 * instruction whose post-execution pc value is NOT "pc + a
 * compile-time-known constant": it is always taken, and its target is
 * computed from a signed displacement added to a base address.
 *
 *   BRA: 0110 0000 dddddddd   (top byte 0x60, "cccc" field = 0000 = T)
 *
 * Confirmed via direct fetch (Motorola/NXP-derived instruction-set
 * references, cross-checked against a second independent source):
 * "If the 8-bit displacement field in the instruction word is zero, a
 * 16-bit displacement (the word immediately following the instruction
 * word) is used ... The value of the program counter used in the
 * calculation is the address of the instruction word plus two -
 * regardless of whether the displacement is byte- or word-sized."
 *
 * So: base = (address of the BRA opcode word) + 2 - always, whether
 * the displacement comes from the opcode's own low byte (nonzero) or
 * from a 16-bit extension word (when the low byte is exactly 0x00).
 * Target pc = base + sign_extend(displacement). Because BRA is
 * unconditional, this is also simply the new pc - there is no
 * "fall-through" case that would need base+2 (skipping the extension
 * word) the way a *conditional* Bcc that doesn't branch will need
 * (deferred to a future Release - see below).
 *
 * A displacement byte of exactly 0x00 can therefore never be used as
 * a literal "branch to base+0" byte displacement - it always signals
 * "read the word extension instead." This is a real, testable
 * consequence, not an edge case to gloss over: byte-form displacements
 * only cover -128..-1 and +1..+127; a true zero-or-word-range target
 * always goes through the word form.
 *
 * MASK/MATCH deliberately pin only the top byte (0x60), leaving the
 * low byte fully wildcarded - this single table row therefore matches
 * all 256 opcodes 0x6000-0x60FF, both the byte-displacement and
 * word-extension sub-forms of the one BRA mnemonic, decoded inside
 * handle_bra itself (the mask/match pair narrows candidates; the
 * handler owns the full opcode's decode, per ADR-0007 - reading the
 * BRA-specific extension word is that same ownership extended
 * naturally to the bytes an instruction's own encoding requires, not
 * a new architectural facet - see docs/README.md for why this is not
 * a new ADR).
 *
 * No adjacency hazard: BSR lives at a structurally different top byte
 * (0x61, cccc=0001=F) and the fourteen real Bcc conditions live at
 * 0x62-0x6F - all three are excluded purely by BRA's own MASK fixing
 * the top byte to 0x60, with no shared opmode-style ambiguity the way
 * ADD/SUB/CMP/AND/OR/EOR's <ea>-field adjacency puzzles required.
 * BSR.B/BSR.W (0x6100-0x61FF) and the fourteen conditional Bcc forms
 * (0x6200-0x6FFF) are this Release's own deliberately-created
 * "future regression opcodes now real" targets for a later Release
 * (R0021/R0022), the same proactive-regression-test pattern CMP.L
 * (R0012) used for CMPA/CMPM before those mnemonics existed.
 *
 * CCR: entirely unaffected. Branch instructions do not read or write
 * any condition code bit - confirmed directly, no boundary-matrix
 * testing needed (the same "no CCR effect at all" shape NOP and
 * am_cpu_reset already established, just for a different reason: NOP
 * does nothing at all, BRA does something real but not to the CCR).
 *
 * No odd-address (target) checking is performed - the same
 * deliberately deferred gap the opcode-fetch path itself already
 * carries (R0004), now also reached via a computed rather than
 * merely incremented pc. See
 * releases/R0020_CPU_Program_Control_Bra/specs/bra_semantics.md.
 */
#define AM_CPU_OPCODE_BRA_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BRA_MATCH ((uint16_t)0x6000u)

/*
 * Bcc - the fourteen real conditional branches (Motorola MC68000
 * Family Programmer's Reference Manual): BRA's own "second wave,"
 * reusing R0020's PC-relative mechanism (same base = opcode address +
 * 2 rule, same byte-vs-word-extension displacement rule) and adding
 * the one thing BRA never needed - reading the CCR and deciding
 * whether to branch at all.
 *
 *   Bcc: 0110 cccc dddddddd   (top nibble 0110, same as BRA/BSR)
 *
 * cccc = 0000 is BRA (R0020, already implemented) and cccc = 0001 is
 * BSR (a distinct mnemonic - subroutine call, not a conditional
 * branch - deferred to its own future Release). The remaining
 * fourteen values, cccc = 0010 through 1111, are true Bcc conditions,
 * each a fully-pinned top byte (0x62-0x6F) - confirmed via direct
 * fetch, cross-checked against a second independent source:
 *
 *   0010 HI  !C & !Z        0x6200   1000 VC  !V             0x6800
 *   0011 LS   C | Z         0x6300   1001 VS   V             0x6900
 *   0100 CC  !C             0x6400   1010 PL  !N             0x6A00
 *   0101 CS   C             0x6500   1011 MI   N             0x6B00
 *   0110 NE  !Z             0x6600   1100 GE  (N==V)          0x6C00
 *   0111 EQ   Z             0x6700   1101 LT  (N!=V)          0x6D00
 *                                    1110 GT  (N==V) & !Z     0x6E00
 *                                    1111 LE   Z | (N!=V)     0x6F00
 *
 * All fourteen use MASK 0xFF00, matching R0020's BRA/BSR family shape
 * exactly (top byte fully pinned, low byte the wildcarded displacement
 * field) - one table row and one handler per condition, per ADR-0007
 * ("no shared/branching handlers": which handler runs is decided
 * purely by mask/match, never by a handler reading the opcode's own
 * condition field at runtime). The branch/no-branch pc computation
 * itself - genuinely identical across all fourteen, and largely
 * identical to R0020's own handle_bra - is factored into one private
 * helper (resolve_conditional_branch, am_cpu.c), the same
 * "extract a shared non-branching helper once N>=2 callers exist"
 * idiom set_nz_flags already established (R0005) - each of the
 * fourteen handlers supplies only its own one-line condition test.
 *
 * The BRANCH-NOT-TAKEN case is the one genuinely new fact BRA never
 * needed: pc must still advance past the FULL instruction, including
 * any extension word - base (byte form) or base+2 (word form) - never
 * the computed target. And even when the branch will NOT be taken,
 * a word-form instruction's own extension word is still READ (its
 * value simply goes unused) - matching real hardware's own
 * unconditional instruction-fetch behavior: a bus fault reading that
 * word occurs regardless of whether the CCR condition holds.
 *
 * CCR: Bcc READS N/Z/V/C but writes none of them, and does not touch
 * X either - sr is byte-identical before and after, the same "no CCR
 * effect at all" shape BRA itself has (R0020), now on an instruction
 * whose behavior genuinely depends on the CCR's own contents.
 *
 * No adjacency hazard: BRA (cccc=0000) and BSR (cccc=0001) are both
 * excluded purely because their own top bytes (0x60, 0x61) fall
 * outside this block's own MASK/MATCH range (0x62-0x6F). See
 * releases/R0021_CPU_Program_Control_Bcc/specs/bcc_semantics.md.
 */
#define AM_CPU_OPCODE_BHI_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BHI_MATCH ((uint16_t)0x6200u)
#define AM_CPU_OPCODE_BLS_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BLS_MATCH ((uint16_t)0x6300u)
#define AM_CPU_OPCODE_BCC_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BCC_MATCH ((uint16_t)0x6400u)
#define AM_CPU_OPCODE_BCS_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BCS_MATCH ((uint16_t)0x6500u)
#define AM_CPU_OPCODE_BNE_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BNE_MATCH ((uint16_t)0x6600u)
#define AM_CPU_OPCODE_BEQ_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BEQ_MATCH ((uint16_t)0x6700u)
#define AM_CPU_OPCODE_BVC_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BVC_MATCH ((uint16_t)0x6800u)
#define AM_CPU_OPCODE_BVS_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BVS_MATCH ((uint16_t)0x6900u)
#define AM_CPU_OPCODE_BPL_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BPL_MATCH ((uint16_t)0x6A00u)
#define AM_CPU_OPCODE_BMI_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BMI_MATCH ((uint16_t)0x6B00u)
#define AM_CPU_OPCODE_BGE_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BGE_MATCH ((uint16_t)0x6C00u)
#define AM_CPU_OPCODE_BLT_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BLT_MATCH ((uint16_t)0x6D00u)
#define AM_CPU_OPCODE_BGT_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BGT_MATCH ((uint16_t)0x6E00u)
#define AM_CPU_OPCODE_BLE_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BLE_MATCH ((uint16_t)0x6F00u)

/*
 * BSR (Branch to Subroutine), RTS (Return from Subroutine) (Motorola
 * MC68000 Family Programmer's Reference Manual): the project's first
 * real use of the stack pointer, and the first handler-initiated
 * Memory WRITE (every prior Memory access from a handler - R0020's
 * BRA, R0021's fourteen Bcc conditions - was a read).
 *
 *   BSR: 0110 0001 dddddddd   (top byte 0x61, cccc=0001)
 *   RTS: 0100 1110 0111 0101  (fixed single-word opcode, 0x4E75)
 *
 * BSR reuses BRA's own PC-relative mechanism exactly (R0020: base =
 * opcode address + 2, same byte-vs-word-extension displacement rule)
 * - confirmed via direct fetch: "the address of the opcode following
 * the BSR is saved on the stack," the SAME address Bcc's own
 * not-taken path already computes (R0021: base for byte form, base+2
 * for word form) - reusing that exact formula, not re-derived. BSR
 * then pushes that return address onto the CURRENT stack (A7, whichever
 * of usp/ssp the Supervisor bit selects - see am_cpu_get_a7 above) as
 * a 32-bit value via am_memory_write32 (the project's first
 * handler-initiated Memory write; am_memory_write32's own doc comment
 * already anticipated exactly this: "callers outside this module
 * (tests, and LATER REAL STORE INSTRUCTIONS)"), decrementing A7 by 4
 * first (pre-decrement, per the standard 68000 stack-grows-downward
 * convention), and finally sets pc to the branch target - unlike Bcc,
 * BSR is unconditional (always "taken"), the same shape BRA has, plus
 * the push.
 *
 * RTS pops a 32-bit return address from the current stack (A7) back
 * into pc, incrementing A7 by 4 afterward (post-increment, undoing
 * BSR's own pre-decrement) - confirmed directly: "the return address
 * is removed from the stack and restored to the program counter."
 *
 * Full 32 bits (not the 24-bit external address bus real silicon
 * exposes) are pushed/popped, consistent with every other register in
 * this project already being represented as a full uint32_t with no
 * 24-bit masking anywhere - not a new gap, the same choice already
 * made throughout.
 *
 * BOTH handlers, on a failed Memory access (push or pop), leave cpu
 * COMPLETELY unmodified and propagate the failure status - the same
 * non-partial-update discipline every prior rejection/failure path
 * has honored (R0020's own extension-word-read failure was the first
 * handler-level failure case; this is the first one involving a
 * WRITE, where an even earlier bail-out is required: the write is
 * attempted before ANY cpu field is touched, so a failed push never
 * leaves A7 decremented without a completed push, or pc updated
 * without a completed push).
 *
 * No new ADR: this is still CPU calling Memory's own public accessor
 * directly (ADR-0005's boundary unchanged - one caller subsystem, now
 * exercised for both read and write, exactly as am_memory_write32's
 * own doc comment already anticipated when written in R0003). See
 * releases/R0022_CPU_Program_Control_Bsr_Rts/specs/bsr_rts_semantics.md.
 */
#define AM_CPU_OPCODE_BSR_MASK  ((uint16_t)0xFF00u)
#define AM_CPU_OPCODE_BSR_MATCH ((uint16_t)0x6100u)
#define AM_CPU_OPCODE_RTS_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_RTS_MATCH ((uint16_t)0x4E75u)

/*
 * ILLEGAL, RTE (Return from Exception) (Motorola MC68000 Family
 * Programmer's Reference Manual): R0279, the project's first real
 * exception - the CPU Architecture milestone's own single
 * highest-significance finding (per CPU_MILESTONE_STATE.md's own
 * repeated flagging, unaddressed across ten consecutive addressing-
 * mode/family-closure Releases, R0269-R0278), finally begun. See
 * ADR-0009 for the full "why a new ADR, why this exact scope" record
 * - this section states only the opcode-level derivation.
 *
 *   ILLEGAL: 0100 1010 1111 1100   (fixed single-word opcode, 0x4AFC)
 *   RTE:     0100 1110 0111 0011   (fixed single-word opcode, 0x4E73)
 *
 * ILLEGAL is the ONE opcode value the MC68000 architecture itself
 * reserves as always-illegal-by-definition, confirmed via direct
 * fetch ("guaranteed to be an illegal instruction... TRAPs to vector
 * number 4") and via a proactive collision grep across the ENTIRE
 * header/source/test tree for `0x4AFC`/`0x4afc` BEFORE writing any
 * code (zero hits) - this is deliberately NOT "any unmatched opcode
 * raises Illegal Instruction": that broader catch-all would silently
 * reclassify AM_ERROR_OPCODE_NOT_IMPLEMENTED's own established
 * "legal but undecoded" contract (see am_status.h's own R0004 doc
 * comment), which dozens of already-frozen regression tests across
 * this codebase's own history currently assert on for opcodes that
 * are legally-defined-but-not-yet-decoded, not architecturally
 * illegal. `handle_illegal` simply calls am_cpu_raise_exception with
 * vector_number=4 and propagates its own status unchanged - the
 * dispatch-table row supplies no logic of its own beyond selecting
 * the vector number, the same "handler owns the opcode's own
 * decode, dispatch owns only mask/match" shape ADR-0007 already
 * establishes, applied here to the SIMPLEST possible handler body.
 *
 * RTE reverses am_cpu_raise_exception's own frame layout exactly:
 * reads sr from the CURRENT ssp (the new top of stack after any
 * exception entry), reads pc from ssp+2, then advances ssp by 6 -
 * undoing exactly one exception entry's own push, the same
 * "handler A's own push, handler B's own pop, verified as exact
 * inverses" pairing BSR/RTS already established (R0022). Both reads
 * are performed into local variables before ANY field of cpu is
 * modified, the same non-partial-update discipline every prior
 * fallible-Memory handler in this codebase honors.
 *
 * *** RTE's own real-hardware privilege requirement (executing RTE
 * outside Supervisor mode should itself raise a Privilege Violation
 * exception, vector 8) was NOT enforced by this Release *** - real
 * privilege checking did not exist anywhere in this codebase yet at
 * the time R0279 was written (confirmed via grep, the same
 * then-current finding R0268's own comment already recorded), and
 * introducing SR-write privilege enforcement was explicitly deferred
 * to its own future Release per ADR-0009's own Future Implications
 * section. RTE here unconditionally popped and restored sr/pc from
 * whatever ssp currently pointed to - a real, stated accuracy
 * limitation, not a silently overclaimed one, matching this
 * project's own established practice (e.g. R0264's own CLR
 * read-before-write documentation, R0022's own deferred odd-address
 * checking).
 *
 * *** R0281 update: this gap is now closed. `handle_rte` checks
 * Supervisor FIRST, before any of its own pop logic runs - see the
 * dedicated doc comment immediately above `handle_rte`'s own
 * definition in am_cpu.c for the full enforcement treatment. ***
 *
 * No adjacency hazard: both are fixed single-word opcodes (MASK
 * 0xFFFF, the same "exact match, no operand fields" shape NOP/RTS
 * already established) at values distinct from every other
 * already-implemented opcode in this codebase - confirmed via the
 * same proactive collision grep as every prior Release.
 *
 * No new ADR beyond ADR-0009 itself (which this Release introduces -
 * see above). See releases/R0279_CPU_Exception_Illegal_Instruction/specs/.
 */
#define AM_CPU_OPCODE_ILLEGAL_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_ILLEGAL_MATCH ((uint16_t)0x4AFCu)
#define AM_CPU_OPCODE_RTE_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_RTE_MATCH ((uint16_t)0x4E73u)

/*
 * RESET, STOP #imm (Motorola MC68000 Family Programmer's Reference
 * Manual): R0301, the LAST two members of the `0x4E70`-`0x4E77`
 * reserved single-word-opcode sub-range this codebase's own doc
 * comments have tracked since early Releases - with both frozen, that
 * entire eight-value range is now 100% COMPLETE (RESET=`0x4E70`,
 * NOP=`0x4E71`, STOP=`0x4E72`, RTE=`0x4E73`, `0x4E74` architecturally
 * unassigned, RTS=`0x4E75`, TRAPV=`0x4E76`, RTR=`0x4E77`). Both fixed
 * opcodes, both privileged - the eighth and ninth callers of
 * `enforce_supervisor_or_raise_privilege_violation` (R0281), still
 * file-local `static` per that helper's own established reasoning.
 *
 * **This Release performs the SEVENTH "own regression opcode now
 * real" correction** (R0018, R0280, R0294, R0295, R0296, R0297, now
 * R0301): STOP's own opcode (`0x4E72`) had served as the canary value
 * since R0297. Replaced with `DIVU.W Dy,Dx` (`0x80C0`) - genuinely
 * unimplemented (confirmed by both a proactive grep AND independently
 * corroborated by `test_cpu_or.c`'s own already-existing
 * `OPCODE_OR_OPMODE_011_SHAPE` regression constant, which already
 * treats this exact value as "DIVU's own unclaimed territory" for a
 * different reason - two independent sources agreeing it is
 * unclaimed). Unlike every prior canary choice in this codebase's own
 * history, this is the FIRST time no genuinely flat, zero-operand-
 * field opcode remains available anywhere in the instruction set this
 * project targets - every remaining unimplemented mnemonic (MOVEM,
 * MULU/MULS/DIVU/DIVS, MOVEP) has real operand fields, so a future
 * canary correction (the eighth) should be expected sooner than any
 * prior gap, and is explicitly anticipated rather than treated as a
 * surprise when DIVU's own Release eventually arrives.
 *
 * **RESET's own real effect is fully out of this codebase's own
 * scope, disclosed explicitly rather than silently approximated**:
 * on real hardware, RESET pulses the external RESET line for
 * connected peripherals for approximately 124 clock cycles - it does
 * NOT reset the CPU's own internal state at all. Since Aminds does
 * not yet model any external bus or peripheral state whatsoever
 * (Manifest Sec 20.1/20.3, blocked until a much later milestone),
 * RESET's own handler has genuinely nothing left to do beyond the
 * privilege check and `pc` advancement - this is not a shortcut, it
 * is the FULL correct behavior for the portion of RESET's own effect
 * that lies within this codebase's own current scope.
 *
 * **STOP's own real effect is PARTIALLY out of scope, and this
 * Release implements exactly the portion that IS in scope**: STOP
 * loads a new full 16-bit `sr` from its own immediate operand (this
 * part is real, observable, and fully implemented/tested), then halts
 * instruction fetching until an interrupt or trace exception occurs.
 * The "halt" half is inherently unobservable in this codebase's own
 * current execution model: `am_cpu_execute_instruction` is a single
 * per-call decode-and-execute step, not a continuously-running loop
 * (ADR-0006), so there is no "keep not fetching" state for STOP to
 * meaningfully enter - that gap is a direct, disclosed consequence of
 * the same "not yet wired into a running loop" scope boundary this
 * codebase's own am_cpu_execute_instruction doc comment has stated
 * since R0004, not a defect specific to STOP.
 *
 * No adjacency hazard: both are fixed single-word opcodes distinct
 * from every other already-implemented opcode in this codebase -
 * confirmed via the same proactive collision grep as every prior
 * Release.
 *
 * NO NEW ADR: reuses `enforce_supervisor_or_raise_privilege_
 * violation` (R0281) and the dispatch mechanism (ADR-0007) - two more
 * table rows.
 */
#define AM_CPU_OPCODE_RESET_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_RESET_MATCH ((uint16_t)0x4E70u)
#define AM_CPU_OPCODE_STOP_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_STOP_MATCH ((uint16_t)0x4E72u)

/*
 * RTR (Motorola MC68000 Family Programmer's Reference Manual): R0296.
 * Fixed single-word opcode (`0x4E77`, MASK `0xFFFF`), the same
 * "exact match, no operand fields" shape NOP/RTS/RTE already
 * established - sitting in the same `0x4E70`-`0x4E77` reserved
 * single-word-opcode sub-range this codebase's own doc comments have
 * tracked since early Releases (RESET=`0x4E70`, NOP=`0x4E71`,
 * STOP=`0x4E72`, RTE=`0x4E73`, `0x4E74` architecturally unassigned on
 * real MC68000 hardware - RTD, which would occupy it, is 68010+ only
 * and out of this project's own target scope - RTS=`0x4E75`,
 * TRAPV=`0x4E76`, RTR=`0x4E77`). Until R0295, `0x4E77` served as this
 * codebase's own "legally-defined-but-undecoded" test canary; this
 * Release makes it real, requiring the FIFTH canary-opcode correction
 * (R0018, R0280, R0294, R0295, now R0296) - see the two corrected
 * test files' own doc comments for the new canary choice.
 *
 * Semantics: pops a 16-bit word from the stack (only its own LOW BYTE
 * is meaningful - the CCR: X/N/Z/V/C, bits 4-0; the reserved bits 7-5
 * are always 0 on real hardware) and merges it into the LOW byte of
 * `sr`, leaving the HIGH byte (Trace/Supervisor/IPL - the "system
 * byte") completely untouched; then pops a 32-bit longword and loads
 * it into `pc`. The SAME 6-byte frame shape RTE's own `0x4E73` already
 * uses (word then longword), but interpreted differently (partial `sr`
 * merge, not a full replacement) and reached via a DIFFERENT register
 * access pattern:
 *
 * **RTR is UNPRIVILEGED, unlike RTE**: RTE explicitly targets `ssp`
 * directly (real hardware always pops an exception-return frame from
 * the supervisor stack, regardless of the CURRENT mode, since RTE can
 * only be reached FROM supervisor mode after the privilege check
 * passes). RTR carries no such constraint - it only ever touches
 * "the current stack," exactly the same `am_cpu_get_a7`/`set_a7`
 * current-mode alias BSR/PEA/JSR/RTS already use unprivileged. This is
 * the third genuinely different register-access pattern this codebase
 * has now catalogued for superficially similar "pop a return frame"
 * operations (RTE's own direct `ssp`; RTS's/now RTR's own current-mode
 * alias; MOVE USP's own direct `usp` field access), each verified
 * independently per R0279's own already-established discipline for
 * exactly this class of mistake.
 *
 * No adjacency hazard: a fixed single-word opcode distinct from every
 * other already-implemented opcode in this codebase - confirmed via
 * the same proactive collision grep as every prior Release.
 *
 * NO NEW ADR: reuses `am_cpu_get_a7`/`set_a7` (ADR unchanged) and the
 * dispatch mechanism (ADR-0007) - one more table row.
 */
#define AM_CPU_OPCODE_RTR_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_RTR_MATCH ((uint16_t)0x4E77u)

/*
 * TRAP (Motorola MC68000 Family Programmer's Reference Manual): R0280,
 * extending R0279's own am_cpu_raise_exception - the smallest of the
 * four candidates ADR-0009's own Future Implications section named,
 * chosen first because it reuses the primitive unchanged and requires
 * no new privilege/alignment machinery.
 *
 *   TRAP #<vector>: 0100 1110 0100 vvvv   (fixed single-word opcode,
 *                    0x4E40-0x4E4F, vv vv = the trap vector's own low
 *                    nibble, 0-15)
 *
 * Vector NUMBER used by am_cpu_raise_exception is `32 + (opcode &
 * 0xF)` - TRAP #0 through #15 map to exception vectors 32-47, the
 * MC68000's own dedicated user-trap range, distinct from ILLEGAL's
 * fixed vector 4. MASK 0xFFF0/MATCH 0x4E40 covers all sixteen vectors
 * with one dispatch-table row; `handle_trap` extracts the low nibble
 * from its own opcode argument to compute the vector, the same
 * "handler owns the opcode's own decode" shape ILLEGAL's own handler
 * already established.
 *
 * *** TRAP's own pushed PC differs from ILLEGAL's own: TRAP always
 * completes normally (it is a software trap, not a fault), so real
 * hardware pushes the address of the NEXT instruction, not TRAP's own
 * address. `handle_trap` therefore advances `cpu->pc` by 2 (TRAP's own
 * fixed single-word length) BEFORE calling am_cpu_raise_exception -
 * the opposite order from `handle_illegal`, which never advances pc
 * at all since ILLEGAL conceptually never "completes." This is the
 * one genuine behavioral difference between the two handlers; every
 * other step (push frame, set Supervisor, clear Trace, jump to
 * handler) is identical, reusing am_cpu_raise_exception verbatim. ***
 *
 * *** Regression-test impact, deliberately NOT silent: TRAP #0
 * (0x4E40) was used as the "legally-defined-but-undecoded" canary
 * opcode in test_cpu_instruction_cycle.c (established R0004) and in
 * this Release's own test_cpu_exception.c (R0279), specifically
 * BECAUSE it was undecoded. With TRAP now real, 0x4E40 decodes to a
 * genuine effect and can no longer serve as that canary. Both sites
 * are updated in this same Release to use NBCD Dn (0x4800, register
 * 0) instead - confirmed via grep to be still entirely unimplemented
 * anywhere in this codebase - preserving each test's own original
 * intent (a legally-defined MC68000 instruction this project simply
 * hasn't decoded yet) without weakening AM_ERROR_OPCODE_NOT_
 * IMPLEMENTED's own "legal but undecoded" contract itself, which
 * remains completely unchanged. This is the same "cross-mnemonic
 * correction, stated explicitly rather than discovered by surprise"
 * discipline R0018's own EOR.B Release already established.
 *
 * No adjacency hazard: distinct nibble range (0x4E40-0x4E4F) from
 * ILLEGAL (0x4AFC), RTE (0x4E73), RESET (0x4E70), NOP (0x4E71), STOP
 * (0x4E72), RTS (0x4E75), TRAPV (0x4E76), RTR (0x4E77) - confirmed via
 * the same proactive collision grep as every prior Release.
 *
 * No new ADR - a named, anticipated extension of ADR-0009's own
 * primitive, not a new architectural boundary. See
 * releases/R0280_CPU_Exception_Trap/specs/.
 */
#define AM_CPU_OPCODE_TRAP_MASK  ((uint16_t)0xFFF0u)
#define AM_CPU_OPCODE_TRAP_MATCH ((uint16_t)0x4E40u)

/*
 * TRAPV (Motorola MC68000 Family Programmer's Reference Manual):
 * R0297. Fixed single-word opcode (`0x4E76`, MASK `0xFFFF`), the same
 * "exact match, no operand fields" shape NOP/RTS/RTE/RTR already
 * established, in the `0x4E70`-`0x4E77` reserved sub-range this
 * codebase's own doc comments have tracked since early Releases
 * (RESET=`0x4E70`, NOP=`0x4E71`, STOP=`0x4E72`, RTE=`0x4E73`, `0x4E74`
 * architecturally unassigned, RTS=`0x4E75`, TRAPV=`0x4E76`,
 * RTR=`0x4E77`). RESET and STOP remain genuinely unimplemented in this
 * same range (both privileged, deliberately deferred - see
 * `CPU_MILESTONE_STATE.md`'s own standing candidate list), so a future
 * canary correction can still draw from this range at least once more.
 * Until R0296, `0x4E76` served as this codebase's own "legally-
 * defined-but-undecoded" test canary; this Release makes it real,
 * requiring the SIXTH canary-opcode correction (R0018, R0280, R0294,
 * R0295, R0296, now R0297) - see the two corrected test files' own doc
 * comments for the new choice.
 *
 * Semantics: TRAPV tests the V (overflow) flag. If `V` is CLEAR, TRAPV
 * is a genuine no-op beyond advancing `pc` by 2 - no exception frame
 * is written, no vector fetch occurs. If `V` is SET, TRAPV raises
 * vector 7 via the SAME `am_cpu_raise_exception` primitive TRAP
 * (R0280) already reuses, pushing the address of the instruction
 * AFTER TRAPV itself (matching TRAP's own already-established
 * "software trap pushes the NEXT instruction's address" convention,
 * the opposite of ILLEGAL's own "never completes, pushes its own
 * address" behavior). TRAPV is UNPRIVILEGED - reaching vector 7's own
 * handler always transitions to Supervisor mode as part of
 * `am_cpu_raise_exception` itself, the same way TRAP already does;
 * TRAPV carries no separate privilege check of its own (unlike RTE).
 *
 * No adjacency hazard: a fixed single-word opcode distinct from every
 * other already-implemented opcode in this codebase - confirmed via
 * the same proactive collision grep as every prior Release.
 *
 * NO NEW ADR: reuses `am_cpu_raise_exception` (ADR-0009) and the
 * dispatch mechanism (ADR-0007) - one more table row.
 */
#define AM_CPU_OPCODE_TRAPV_MASK  ((uint16_t)0xFFFFu)
#define AM_CPU_OPCODE_TRAPV_MATCH ((uint16_t)0x4E76u)

/*
 * Scc Dn (Set according to Condition) (Motorola MC68000 Family
 * Programmer's Reference Manual): reuses the same sixteen condition
 * values Bcc's own cccc field uses (R0021), but ALL sixteen are real
 * here - including cccc=0000 (T, "ST": always sets) and cccc=0001
 * (F, "SF": always clears), which are BRA/BSR's own reserved slots in
 * Bcc's opcode space, not Scc's. Sets the destination Dn's own LOW
 * BYTE to 0xFF if the condition holds, 0x00 otherwise - the upper
 * three bytes are preserved untouched (the same masked-preserve
 * partial-width idiom MOVE.B/EXT.W established, R0007/R0009). No
 * branching, no extension word, no CCR effect at all (Scc only
 * READS the CCR) - the simplest instruction shape this family has.
 *
 *   Scc Dn: 0101 cccc 11000 rrr
 *
 * Ground-truth-verified (Musashi 68000 core's own opcode table,
 * cross-checked the same way R0016's own EOR ambiguity was resolved):
 * `scc 8 . d 0101....11000...` confirms the fixed bit pattern
 * `11000` at bits 7-3, distinguishing Scc's Dn-direct form from
 * DBcc's own `11001` marker one bit over (DBcc: `0101 cccc 11001
 * rrr` - a related mnemonic sharing Scc's own top nibble and
 * opmode-11 slot, correctly excluded here, deferred to its own
 * future Release) - the same "one instruction reuses a sibling's
 * otherwise-reserved mode slot" adjacency shape CMPM already
 * established relative to CMP/EOR's own opmode ranges (R0012, R0017).
 *
 * `AM_CPU_OPCODE_S<cc>_MASK = 0xFFF8`,
 * `AM_CPU_OPCODE_S<cc>_MATCH = 0x50C0 | (cccc << 8)`.
 *
 * Sixteen SEPARATE table rows, one per condition - the same "one row
 * per condition, with the condition value baked into that row's own
 * MATCH" shape Bcc's own fourteen rows already established (R0021),
 * NOT a single shared row that decodes cccc at runtime (ADR-0007's
 * "no shared/branching handlers" - which of the sixteen handlers runs
 * is decided purely by the dispatch table's own mask/match, never by
 * a handler reading the opcode's own condition field). Consequently
 * the MASK must FIX the entire condition field (bits 11-8) for each
 * row, wildcarding only the 3-bit register field (bits 2-0) - the
 * same role bits 2-0 play in Bcc's own displacement byte being the
 * only wildcarded field. A wrong mask (first `0xF1F8`, copied from the
 * two-operand Dn,Dn instructions' own shape without re-deriving it for
 * this genuinely different field layout; then `0xF0F8`, which
 * wildcards the condition field entirely - appropriate only for a
 * single-shared-row design this Release does NOT use) both caused
 * later conditions' own opcodes to be silently intercepted by an
 * earlier condition's own overly-loose row. Caught by this Release's
 * own exhaustive truth-table testing, not assumed correct from either
 * mask's shape "looking similar enough" to a prior pattern - see
 * releases/R0023_CPU_Program_Control_Scc/specs/scc_semantics.md.
 *
 * No adjacency hazard: the full-EA (non-Dn-direct) form of Scc
 * (`Scc <ea>` for memory destinations) shares this same `cccc 11`
 * prefix but with `mode != 000` - out of scope (Dn-direct only, this
 * project's own consistent posture since R0008); DBcc's own `11001`
 * marker is a fully disjoint bit pattern from Scc's own `11000`,
 * proven by a dedicated regression test.
 */
#define AM_CPU_OPCODE_ST_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_ST_MATCH ((uint16_t)0x50C0u)
#define AM_CPU_OPCODE_SF_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SF_MATCH ((uint16_t)0x51C0u)
#define AM_CPU_OPCODE_SHI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SHI_MATCH ((uint16_t)0x52C0u)
#define AM_CPU_OPCODE_SLS_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SLS_MATCH ((uint16_t)0x53C0u)
#define AM_CPU_OPCODE_SCC_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SCC_MATCH ((uint16_t)0x54C0u)
#define AM_CPU_OPCODE_SCS_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SCS_MATCH ((uint16_t)0x55C0u)
#define AM_CPU_OPCODE_SNE_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SNE_MATCH ((uint16_t)0x56C0u)
#define AM_CPU_OPCODE_SEQ_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SEQ_MATCH ((uint16_t)0x57C0u)
#define AM_CPU_OPCODE_SVC_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SVC_MATCH ((uint16_t)0x58C0u)
#define AM_CPU_OPCODE_SVS_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SVS_MATCH ((uint16_t)0x59C0u)
#define AM_CPU_OPCODE_SPL_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SPL_MATCH ((uint16_t)0x5AC0u)
#define AM_CPU_OPCODE_SMI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SMI_MATCH ((uint16_t)0x5BC0u)
#define AM_CPU_OPCODE_SGE_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SGE_MATCH ((uint16_t)0x5CC0u)
#define AM_CPU_OPCODE_SLT_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SLT_MATCH ((uint16_t)0x5DC0u)
#define AM_CPU_OPCODE_SGT_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SGT_MATCH ((uint16_t)0x5EC0u)
#define AM_CPU_OPCODE_SLE_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_SLE_MATCH ((uint16_t)0x5FC0u)

/*
 * DBcc (Test Condition, Decrement and Branch) (Motorola MC68000
 * Family Programmer's Reference Manual): the last of the three
 * condition-code-consuming Program Control families (after Bcc,
 * R0021, and Scc, R0023) - reuses the same sixteen condition values,
 * all sixteen real here too (DBT, cccc=0000, "always terminate" -
 * never branches; DBRA/DBF, cccc=0001, "never terminate" - the
 * extremely common unconditional decrement-loop form).
 *
 *   DBcc: 0101 cccc 11001 rrr
 *
 * Ground-truth-verified (Musashi 68000 core's own opcode table, the
 * same source that resolved R0023's own mask-derivation bug):
 * `dbcc 16 . . 0101....11001...` - the `11001` marker one bit over
 * from Scc's own `11000` (see AM_CPU_OPCODE_ST_MASK's own doc comment
 * above). `AM_CPU_OPCODE_DB<cc>_MASK = 0xFFF8`,
 * `AM_CPU_OPCODE_DB<cc>_MATCH = 0x50C8 | (cccc << 8)` - sixteen
 * SEPARATE table rows, one per condition, using R0023's own
 * corrected mask shape directly (fix the ENTIRE condition field for
 * each row, wildcard only the 3-bit register field) - NOT
 * re-deriving from scratch or copying a different instruction's own
 * shape, precisely the mistake R0023 made and fixed for Scc.
 *
 * Effect, confirmed via direct fetch and cross-checked against the
 * Musashi core's own implementation: an extension word (always word-
 * sized - "No short 8 bit form is available") immediately follows the
 * opcode and is ALWAYS read, regardless of outcome - the same
 * unconditional-instruction-fetch discipline Bcc's own word-extension
 * form established (R0021). If the condition holds, nothing else
 * happens: pc advances past the extension word (base+2), the
 * specified Dn is untouched. If the condition does NOT hold: the
 * specified Dn's own LOW WORD is decremented by 1 (masked-preserve,
 * upper word untouched - the same partial-width idiom EXT.W/MOVE.W
 * established); if the new low word is NOT 0xFFFF, branch to
 * base+displacement (the same PC-relative rule BRA/Bcc/BSR all use);
 * if it IS 0xFFFF (the counter expired), fall through to base+2
 * instead. The register is decremented in both the branch and
 * fall-through sub-cases - only whether pc branches differs.
 *
 * CCR: entirely unaffected - the same "no CCR effect at all" shape
 * every Program Control instruction so far has (BRA, Bcc, BSR, RTS,
 * Scc).
 *
 * No adjacency hazard: Scc's own `11000` marker is a fully disjoint
 * bit pattern from DBcc's own `11001`, proven by a dedicated
 * regression test from DBcc's own side (mirroring the one R0023
 * already added from Scc's side). See
 * releases/R0024_CPU_Program_Control_Dbcc/specs/dbcc_semantics.md.
 */
#define AM_CPU_OPCODE_DBT_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBT_MATCH ((uint16_t)0x50C8u)
#define AM_CPU_OPCODE_DBRA_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBRA_MATCH ((uint16_t)0x51C8u)
#define AM_CPU_OPCODE_DBHI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBHI_MATCH ((uint16_t)0x52C8u)
#define AM_CPU_OPCODE_DBLS_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBLS_MATCH ((uint16_t)0x53C8u)
#define AM_CPU_OPCODE_DBCC_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBCC_MATCH ((uint16_t)0x54C8u)
#define AM_CPU_OPCODE_DBCS_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBCS_MATCH ((uint16_t)0x55C8u)
#define AM_CPU_OPCODE_DBNE_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBNE_MATCH ((uint16_t)0x56C8u)
#define AM_CPU_OPCODE_DBEQ_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBEQ_MATCH ((uint16_t)0x57C8u)
#define AM_CPU_OPCODE_DBVC_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBVC_MATCH ((uint16_t)0x58C8u)
#define AM_CPU_OPCODE_DBVS_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBVS_MATCH ((uint16_t)0x59C8u)
#define AM_CPU_OPCODE_DBPL_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBPL_MATCH ((uint16_t)0x5AC8u)
#define AM_CPU_OPCODE_DBMI_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBMI_MATCH ((uint16_t)0x5BC8u)
#define AM_CPU_OPCODE_DBGE_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBGE_MATCH ((uint16_t)0x5CC8u)
#define AM_CPU_OPCODE_DBLT_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBLT_MATCH ((uint16_t)0x5DC8u)
#define AM_CPU_OPCODE_DBGT_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBGT_MATCH ((uint16_t)0x5EC8u)
#define AM_CPU_OPCODE_DBLE_MASK  ((uint16_t)0xFFF8u)
#define AM_CPU_OPCODE_DBLE_MATCH ((uint16_t)0x5FC8u)

/*
 * MC68000 register file.
 *
 * `a` holds only A0-A6 (7 entries): A7 is not a physical register on
 * the MC68000, it is an alias for either `usp` or `ssp` below,
 * selected by the Supervisor bit (AM_CPU_SR_SUPERVISOR) in `sr`. As of
 * R0022, am_cpu_get_a7()/am_cpu_set_a7() (declared below) resolve this
 * alias - added by the Release that first genuinely needs it (BSR/RTS,
 * the project's first real stack-pointer-based instructions), exactly
 * as anticipated when they were deliberately deferred (R0004 through
 * R0021: "unexercised, speculative surface... added by the Release
 * that decodes instructions and genuinely needs them").
 */
typedef struct am_cpu {
    int initialized;

    uint32_t d[8];    /* D0-D7 */
    uint32_t a[7];    /* A0-A6 */
    uint32_t usp;      /* User Stack Pointer */
    uint32_t ssp;      /* Supervisor Stack Pointer */
    uint32_t pc;       /* Program Counter */
    uint16_t sr;       /* Status Register: system byte + CCR low byte */
} am_cpu_t;

/*
 * Constructs cpu to a deterministic default state: every register 0,
 * including sr. This is the C-level "the object exists" step - it is
 * NOT the MC68000 RESET exception (see am_cpu_reset below), analogous
 * to a chip being present on the board before a reset pulse ever
 * reaches it.
 */
am_status_t am_cpu_init(am_cpu_t *cpu);

/*
 * Resolves the A7 alias (Motorola MC68000 Family Programmer's
 * Reference Manual): A7 is `ssp` when the Supervisor bit
 * (AM_CPU_SR_SUPERVISOR) is set in `cpu->sr`, `usp` otherwise -
 * confirmed directly, the standard MC68000 dual-stack-pointer model.
 * Public (not a private am_cpu.c helper like set_nz_flags) because
 * it resolves a register-file *aliasing* fact intrinsic to the
 * public am_cpu_t model itself, the same category of fact
 * am_cpu_dump_state already exposes for the rest of the register
 * file - not merely an internal computation convenience.
 *
 * Params: cpu - must be initialized.
 *         out_value - receives the resolved A7 value on AM_OK.
 *                     Unmodified otherwise.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL cpu or out_value),
 *          AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_cpu_get_a7(const am_cpu_t *cpu, uint32_t *out_value);

/*
 * Writes through the A7 alias (see am_cpu_get_a7 above): updates
 * whichever of `ssp`/`usp` the Supervisor bit currently selects,
 * leaving the other one untouched.
 *
 * Params: cpu - must be initialized.
 *         value - the new A7 value.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL cpu),
 *          AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_cpu_set_a7(am_cpu_t *cpu, uint32_t value);

/*
 * Executes the documented MC68000 RESET exception sequence (Motorola
 * MC68000 Programmer's Reference Manual): reads the initial SSP from
 * memory address 0x00000000 and the initial PC from address
 * 0x00000004 (both as big-endian 32-bit values, via memory's own
 * am_memory_read32 accessor - see ADR-0005), then sets sr to 0x2700
 * (Supervisor=1, Trace=0, interrupt priority mask=7). D0-D7, A0-A6 and
 * usp are left unmodified: real MC68000 RESET does not touch them.
 *
 * Both memory reads are performed into local variables before any
 * field of cpu is modified, so a failed read (e.g. an uninitialized or
 * NULL memory) never leaves cpu partially updated.
 *
 * No odd-address (alignment) check is performed on the vector
 * addresses - see the "Known Architectural Gaps" section of
 * reset_exception_sequence.md for why this is deliberately deferred.
 *
 * Requires cpu to already be initialized (AM_ERROR_NOT_INITIALIZED
 * otherwise). Idempotent for a given, unchanged memory content.
 *
 * Params: cpu - the CPU whose state is set by this sequence.
 *         memory - the Memory subsystem RESET reads the vector from.
 *                  const: RESET never writes to memory. Must already
 *                  be initialized.
 * Returns: AM_OK, or AM_ERROR_INVALID_ARGUMENT / AM_ERROR_NOT_INITIALIZED
 *          (propagated from either cpu or the memory read - see
 *          am_memory_read32).
 */
am_status_t am_cpu_reset(am_cpu_t *cpu, const am_memory_t *memory);

/*
 * Raises a real MC68000 exception (Motorola MC68000 Family
 * Programmer's Reference Manual, Sec 6 "Exception Processing"):
 * reads the exception vector's own handler address from
 * `vector_number * 4` (extending am_cpu_reset's own literal-address
 * vector-read precedent to a general vector, ADR-0005's own boundary
 * unchanged - still a direct am_memory_read32 call, no bus
 * abstraction), pushes a 6-byte exception stack frame (the CURRENT
 * sr, then the CURRENT pc) onto the Supervisor Stack Pointer
 * EXPLICITLY - never through am_cpu_get_a7/am_cpu_set_a7's own
 * current-mode-dependent A7 alias, since an exception raised FROM
 * user mode must still target ssp, not usp (the same distinction
 * that made this Release's own primitive genuinely different from
 * BSR's/RTS's own R0022 precedent, not a copy of it) - then sets sr
 * to Supervisor=1, Trace=0 (preserving the interrupt priority mask
 * and every CCR bit unchanged, since only the system half of sr is
 * modified by exception entry), and sets pc to the vector's own
 * handler address.
 *
 * Real hardware push order (confirmed via direct fetch): pc is
 * pushed first (ending up at the HIGHER of the two stack addresses,
 * ssp+2), sr is pushed second (ending up at ssp+0, the new top of
 * stack) - the frame layout RTE must later reverse. Both memory
 * writes are attempted before ANY field of cpu is modified; if the
 * FIRST write (pc, at the higher address) fails, cpu AND memory are
 * both completely untouched. If the SECOND write (sr) fails, cpu is
 * still left completely untouched, but the FIRST write's own pc
 * value already sits in memory - this mirrors a real bus fault
 * partway through a multi-word push (real hardware cannot "un-write"
 * bytes already placed on the bus either), stated explicitly here
 * rather than overclaimed as full atomicity.
 *
 * This is a new, ADR-0006-style isolated primitive (see ADR-0009):
 * reachable today only via direct host-test calls and via the single
 * real trigger this Release wires (the ILLEGAL instruction, opcode
 * 0x4AFC, vector 4) - not embedded in any general "any unmatched
 * opcode raises Illegal Instruction" catch-all, which would silently
 * reclassify AM_ERROR_OPCODE_NOT_IMPLEMENTED's own established
 * "legal but undecoded" contract that dozens of already-frozen
 * regression tests currently assert on.
 *
 * No odd-address (alignment) check is performed on the vector address
 * or the stack-frame addresses - the same deliberately deferred gap
 * am_cpu_reset's own vector reads and BSR's/RTS's own stack accesses
 * already carry.
 *
 * Requires cpu to already be initialized (AM_ERROR_NOT_INITIALIZED
 * otherwise).
 *
 * Params: cpu - the CPU raising the exception; sr/pc/ssp are read
 *               (to build the frame) and then updated on success.
 *         memory - the Memory subsystem the vector is read from and
 *                  the frame is pushed to. Must already be
 *                  initialized.
 *         vector_number - the exception vector number (0-255); the
 *               handler address is read from `vector_number * 4`.
 * Returns: AM_OK, or AM_ERROR_INVALID_ARGUMENT / AM_ERROR_NOT_INITIALIZED
 *          (propagated from cpu or from either memory access).
 *
 * See releases/R0279_CPU_Exception_Illegal_Instruction/specs/.
 */
am_status_t am_cpu_raise_exception(am_cpu_t *cpu, am_memory_t *memory, uint8_t vector_number);

/*
 * Raises Address Error (vector 3) - R0310, ADR-0010. A SECOND,
 * genuinely differently-shaped exception-entry primitive, deliberately
 * NOT sharing am_cpu_raise_exception's own signature: real MC68000
 * hardware's own Address Error trap pushes the "Group 0" frame (7
 * words / 14 bytes: PC, SR, the instruction register IR, the
 * faulting access address, and a status word), not the simple 6-byte
 * (PC, SR) frame every other trigger in this codebase uses. Cross-
 * checked directly against Musashi's own `m68ki_stack_frame_buserr`
 * before any code was written, the same discipline R0304's/R0306's/
 * R0309's own explicit lessons established.
 *
 * Frame layout, `ssp-14` (new top of stack) through `ssp-1`, real
 * hardware's own push order preserved exactly:
 *   ssp+0  (2 bytes): status word - bit4=R/W (0=write,1=read),
 *                      bit3=instruction/not (1=instruction,0=not),
 *                      bits2-0=3-bit function code
 *   ssp+2  (4 bytes): the faulting access address
 *   ssp+6  (2 bytes): IR (instruction register) - see below
 *   ssp+8  (2 bytes): sr (the PRE-exception value)
 *   ssp+10 (4 bytes): pc
 *
 * The IR field is a DISCLOSED PLACEHOLDER (always 0x0000) for this
 * Release's own instruction-fetch trigger specifically: the opcode
 * fetch that would have populated a real IR never successfully
 * completes when the fetch address itself is the fault, and this
 * codebase's own single-call decode-and-execute model (ADR-0006)
 * does not track a persistent "current instruction register" as CPU
 * state between calls - there is no real value to report, not merely
 * an unimplemented one. See ADR-0010's own Consequences section.
 *
 * `vector_number` is NOT a parameter - Address Error is always vector
 * 3, unlike TRAP's own operand-derived vector; the caller who
 * eventually extends this to DATA-access triggers should keep it this
 * way rather than genericizing prematurely.
 *
 * Sets Supervisor and clears Trace, matching am_cpu_raise_exception's
 * own established behavior. On any Memory access failure (the vector
 * read, or any of the five frame writes), returns the failing status
 * immediately; earlier frame writes already committed in the same
 * call are NOT rolled back - the same disclosed non-atomicity
 * am_cpu_raise_exception's own doc comment already establishes for
 * its own two-write frame, now extended to a five-write one.
 *
 * Wired to exactly ONE real trigger by this Release:
 * am_cpu_execute_instruction's own very first check, an odd `pc` at
 * instruction-fetch time - every instruction already flows through
 * this single choke point, so this covers the lowest-risk possible
 * trigger. Word/long DATA-access alignment checking (inside
 * individual instruction handlers' own Memory reads/writes) is
 * explicitly NOT wired by this Release - see ADR-0010's own Future
 * Implications.
 *
 * Requires cpu to already be initialized (AM_ERROR_NOT_INITIALIZED
 * otherwise).
 *
 * Params: cpu - the CPU raising the exception; sr/pc/ssp are read
 *               (to build the frame) and then updated on success.
 *         memory - the Memory subsystem the vector is read from and
 *                  the frame is pushed to. Must already be
 *                  initialized.
 *         fault_address - the address whose own access triggered the
 *               error (for this Release's own trigger, always the
 *               odd `pc` value itself).
 *         function_code - the 3-bit MC68000 function code (2=user
 *               program, 6=supervisor program, for this Release's own
 *               instruction-fetch trigger).
 *         is_write - 0 for a read access, nonzero for a write.
 *         is_instruction - nonzero if the faulting access was an
 *               instruction fetch, 0 if a data access.
 * Returns: AM_OK, or AM_ERROR_INVALID_ARGUMENT / AM_ERROR_NOT_INITIALIZED
 *          (propagated from cpu or from any of the six memory accesses).
 *
 * See releases/R0310_CPU_Address_Error_Instruction_Fetch/specs/.
 */
am_status_t am_cpu_raise_address_error(am_cpu_t *cpu, am_memory_t *memory,
                                        uint32_t fault_address, uint8_t function_code,
                                        uint8_t is_write, uint8_t is_instruction);

/*
 * Formats cpu's registers (D0-D7, A0-A6, SSP, USP, PC, SR) as
 * human-readable hexadecimal text into buffer, for Host-Side test
 * output and debugging (Manifest Sec 23.1, Observability). No dynamic
 * allocation: buffer is caller-owned.
 *
 * Params: cpu - must be initialized.
 *         buffer - caller-owned output buffer.
 *         buffer_size - size of buffer in bytes.
 * Returns: AM_OK on success, AM_ERROR_INVALID_ARGUMENT if cpu/buffer
 *          is NULL or buffer_size is too small to hold the formatted
 *          text (including the terminating NUL), AM_ERROR_NOT_INITIALIZED
 *          if cpu is not initialized.
 */
am_status_t am_cpu_dump_state(const am_cpu_t *cpu, char *buffer,
                               size_t buffer_size);

/*
 * Executes exactly one MC68000 instruction: fetches the 16-bit opcode
 * word at cpu->pc (via am_memory_read16 - ADR-0005's CPU<->Memory
 * direct-call scope, unchanged: CPU still calls Memory directly, never
 * through a Machine Bus. As of R0020, handle_bra also calls
 * am_memory_read16 directly for its own conditional extension-word
 * read - a second CALL SITE within the CPU subsystem, but not a second
 * CALLER in ADR-0005's sense: the ADR's "one caller" is about which
 * SUBSYSTEM talks to Memory (CPU, not a bus), not a literal count of
 * call sites inside CPU's own code - see docs/README.md,
 * releases/R0020_CPU_Program_Control_Bra/), decodes it
 * against a private opcode dispatch table (see ADR-0007;
 * releases/R0005_CPU_Instruction_Decoding/specs/cpu_dispatch_table.md),
 * and if recognized, performs its documented effect and advances
 * cpu->pc past the opcode word (and any extension words that specific
 * instruction consumes - none, for every register-direct Dn,Dn
 * instruction this Release decodes, and none for MOVE.L (An),Dn
 * either (R0025) - its own Memory access is a data fetch via an
 * already-held address, not an extension word): NOP, MOVEQ, CLR.L, NOT.L, SWAP,
 * EXT.W, EXT.L, MOVE.L/W/B Dn,Dn, ADD.L/B/W Dn,Dn, SUB.L/B/W Dn,Dn,
 * CMP.L/B/W Dn,Dn, AND.L/B/W Dn,Dn, OR.L/B/W Dn,Dn, EOR.L/B/W Dn,Dn -
 * except BRA (R0020), the fourteen Bcc conditions (R0021), BSR/RTS
 * (R0022), Scc (R0023), and DBcc (R0024) - the Program Control
 * instructions. BRA/Bcc each conditionally read one 16-bit extension
 * word and set cpu->pc to a computed value rather than a fixed +2
 * (see AM_CPU_OPCODE_BRA_MASK's and AM_CPU_OPCODE_BHI_MASK's own doc
 * comments above). BSR does the same PC-relative computation as BRA,
 * plus pushes a 32-bit return address onto the current stack (A7) via
 * am_memory_write32 - the project's first handler-initiated Memory
 * WRITE; RTS pops that address back into pc via am_memory_read32 (see
 * AM_CPU_OPCODE_BSR_MASK's own doc comment above). Scc reads no
 * Memory at all and never touches pc beyond the usual +2 - it only
 * writes a data register's own low byte (see AM_CPU_OPCODE_ST_MASK's
 * own doc comment above). DBcc always reads a 16-bit extension word
 * (regardless of outcome), and either decrements a Dn's own low word
 * and conditionally branches, or leaves the register untouched and
 * advances pc past the extension word (see AM_CPU_OPCODE_DBT_MASK's
 * own doc comment above). MOVE.L (An),Dn (R0025) reads a 32-bit value
 * from Memory at the address held in An (A7 resolved via
 * am_cpu_get_a7, never indexed directly) - the CPU Architecture
 * milestone's first memory-addressing-mode instruction, but its own
 * pc still advances by a fixed +2 like every register-only
 * instruction, since the Memory access replaces reading a register's
 * own value, not an extension word (see
 * AM_CPU_OPCODE_MOVE_L_AI_DN_MASK's own doc comment above). MOVE.L
 * Dn,(An) (R0026) is the reverse: it WRITES a 32-bit value to Memory
 * at the address held in An (A7 resolved the same way) - the first
 * MOVE handler to itself call am_memory_write32, reusing
 * read_address_register unchanged on the destination side this time
 * (see AM_CPU_OPCODE_MOVE_L_DN_AI_MASK's own doc comment above).
 *
 * This is a CPU-subsystem-local primitive, deliberately NOT wired into
 * am_machine_step - see ADR-0006. am_machine_step's meaning is still
 * deferred to the Machine Timing milestone (see am_machine.h,
 * releases/R0002_Machine_Skeleton/specs/execution_lifecycle.md); this
 * Release must not silently redefine it. am_machine.c/am_machine.h are
 * not modified by this Release (verified: empty git diff).
 *
 * Only NOP, MOVEQ, CLR.L, NOT.L, SWAP, EXT.W, EXT.L, MOVE.L Dn,Dn,
 * MOVE.B Dn,Dn, MOVE.W Dn,Dn, ADD.L Dn,Dn, ADD.B Dn,Dn, ADD.W Dn,Dn,
 * SUB.L Dn,Dn, SUB.B Dn,Dn, SUB.W Dn,Dn, CMP.L Dn,Dn, CMP.B Dn,Dn,
 * CMP.W Dn,Dn, AND.L Dn,Dn, AND.B Dn,Dn, AND.W Dn,Dn, OR.L Dn,Dn,
 * OR.B Dn,Dn, OR.W Dn,Dn, EOR.L Dn,Dn, EOR.B Dn,Dn, EOR.W Dn,Dn, BRA,
 * BHI, BLS, BCC, BCS, BNE, BEQ, BVC, BVS, BPL, BMI, BGE, BLT, BGT, BLE,
 * BSR, RTS, ST, SF, SHI, SLS, SCC, SCS, SNE, SEQ, SVC, SVS, SPL, SMI,
 * SGE, SLT, SGT, SLE, DBT, DBRA, DBHI, DBLS, DBCC, DBCS, DBNE, DBEQ,
 * DBVC, DBVS, DBPL, DBMI, DBGE, DBLT, DBGT, DBLE, MOVE.L (An),Dn,
 * MOVE.L Dn,(An), MOVE.B (An),Dn, MOVE.W (An),Dn, MOVE.B Dn,(An),
 * MOVE.W Dn,(An), MOVE.L (An)+,Dn, MOVE.L Dn,(An)+, MOVE.B (An)+,Dn,
 * MOVE.W (An)+,Dn, MOVE.B Dn,(An)+, MOVE.W Dn,(An)+, MOVE.L -(An),Dn,
 * MOVE.L Dn,-(An), MOVE.B -(An),Dn, MOVE.W -(An),Dn, MOVE.B Dn,-(An),
 * MOVE.W Dn,-(An), MOVE.L (d16,An),Dn, MOVE.L Dn,(d16,An), MOVE.B
 * (d16,An),Dn, MOVE.W (d16,An),Dn, MOVE.B Dn,(d16,An), MOVE.W
 * Dn,(d16,An), MOVE.L (d8,An,Xn),Dn, MOVE.L Dn,(d8,An,Xn), MOVE.B
 * (d8,An,Xn),Dn, MOVE.W (d8,An,Xn),Dn, MOVE.B Dn,(d8,An,Xn), MOVE.W
 * Dn,(d8,An,Xn), MOVE.L (xxx).W,Dn, MOVE.L Dn,(xxx).W, MOVE.B
 * (xxx).W,Dn, MOVE.W (xxx).W,Dn, MOVE.B Dn,(xxx).W, MOVE.W
 * Dn,(xxx).W, MOVE.L (xxx).L,Dn, MOVE.L Dn,(xxx).L, MOVE.B
 * (xxx).L,Dn, MOVE.W (xxx).L,Dn, MOVE.B Dn,(xxx).L, MOVE.W
 * Dn,(xxx).L, MOVE.L (d16,PC),Dn, MOVE.B (d16,PC),Dn, MOVE.W
 * (d16,PC),Dn, MOVE.L (d8,PC,Xn),Dn, MOVE.B (d8,PC,Xn),Dn, MOVE.W
 * (d8,PC,Xn),Dn, MOVE.L #imm,Dn, MOVE.B #imm,Dn, MOVE.W #imm,Dn,
 * ADD.L (An),Dn, ADD.L Dn,(An), ADD.B (An),Dn, ADD.W (An),Dn, ADD.B
 * Dn,(An), ADD.W Dn,(An), ADD.L (An)+,Dn, ADD.L Dn,(An)+, ADD.B
 * (An)+,Dn, ADD.W (An)+,Dn, ADD.B Dn,(An)+, ADD.W Dn,(An)+, ADD.L
 * -(An),Dn, ADD.L Dn,-(An), ADD.B -(An),Dn, ADD.W -(An),Dn, ADD.B
 * Dn,-(An), ADD.W Dn,-(An), ADD.L (d16,An),Dn, ADD.L Dn,(d16,An),
 * ADD.B (d16,An),Dn, ADD.W (d16,An),Dn, ADD.B Dn,(d16,An), ADD.W
 * Dn,(d16,An), ADD.L (d8,An,Xn),Dn, ADD.L Dn,(d8,An,Xn), ADD.B
 * (d8,An,Xn),Dn, ADD.W (d8,An,Xn),Dn, ADD.B Dn,(d8,An,Xn), ADD.W
 * Dn,(d8,An,Xn), ADD.L (xxx).W,Dn, ADD.L Dn,(xxx).W, ADD.B (xxx).W,Dn,
 * ADD.W (xxx).W,Dn, ADD.B Dn,(xxx).W, ADD.W Dn,(xxx).W, ADD.L (xxx).L,Dn,
 * ADD.L Dn,(xxx).L, ADD.B (xxx).L,Dn, ADD.W (xxx).L,Dn, ADD.B Dn,(xxx).L,
 * ADD.W Dn,(xxx).L, ADD.L (d16,PC),Dn, ADD.B (d16,PC),Dn,
 * ADD.W (d16,PC),Dn, ADD.L (d8,PC,Xn),Dn, ADD.B (d8,PC,Xn),Dn,
 * ADD.W (d8,PC,Xn),Dn, ADD.L #imm,Dn, ADD.B #imm,Dn, ADD.W #imm,Dn and
 * SUB.L (An),Dn, SUB.L Dn,(An), SUB.B (An),Dn, SUB.W (An),Dn, SUB.B
 * Dn,(An), SUB.W Dn,(An), SUB.L (An)+,Dn, SUB.B (An)+,Dn, SUB.W
 * (An)+,Dn, SUB.L Dn,(An)+, SUB.B Dn,(An)+, SUB.W Dn,(An)+, SUB.L
 * -(An),Dn, SUB.L Dn,-(An), SUB.B -(An),Dn, SUB.W -(An),Dn, SUB.B Dn,-(An), SUB.W Dn,-(An),
 * SUB.L (d16,An),Dn, SUB.L Dn,(d16,An), SUB.B (d16,An),Dn, SUB.W (d16,An),Dn, SUB.B
 * Dn,(d16,An), SUB.W Dn,(d16,An), CLR.B Dn, CLR.W Dn, NOT.B Dn, NOT.W Dn, SUB.L
 * (d8,An,Xn),Dn, SUB.L Dn,(d8,An,Xn), SUB.B (d8,An,Xn),Dn, SUB.W
 * (d8,An,Xn),Dn, SUB.B Dn,(d8,An,Xn), SUB.W Dn,(d8,An,Xn), SUB.L
 * (xxx).W,Dn, SUB.L Dn,(xxx).W, SUB.B (xxx).W,Dn, SUB.W (xxx).W,Dn,
 * SUB.B Dn,(xxx).W, SUB.W Dn,(xxx).W, SUB.L (xxx).L,Dn, SUB.L
 * Dn,(xxx).L, SUB.B (xxx).L,Dn, SUB.W (xxx).L,Dn, SUB.B Dn,(xxx).L,
 * SUB.W Dn,(xxx).L, SUB.L (d16,PC),Dn, SUB.B (d16,PC),Dn,
 * SUB.W (d16,PC),Dn, SUB.L (d8,PC,Xn),Dn, SUB.B (d8,PC,Xn),Dn,
 * SUB.W (d8,PC,Xn),Dn, SUB.L #imm,Dn, SUB.B #imm,Dn,
 * SUB.W #imm,Dn are currently
 * decoded. Any other opcode is fetched, recognized as
 * unimplemented, and rejected via
 * AM_ERROR_OPCODE_NOT_IMPLEMENTED - not the real MC68000 Illegal
 * Instruction exception (vector 4): most rejected opcodes are legally
 * defined 68000 instructions Aminds has simply not decoded yet, not
 * architecturally illegal ones (Manifest Sec 20.2, Sec 4.2). On
 * rejection, cpu is left completely unmodified - pc is NOT advanced -
 * mirroring the non-partial-update discipline am_cpu_reset already
 * established.
 *
 * R0310/ADR-0010: cpu->pc IS now checked for odd-address alignment
 * BEFORE the opcode fetch is even attempted - if odd, the fetch is
 * never tried at all, and am_cpu_raise_address_error (vector 3) is
 * called instead, with the odd pc itself as the faulting address.
 * This closes the specific gap this doc comment used to describe for
 * the instruction-fetch path only; word/long DATA-access alignment
 * (inside individual instruction handlers' own Memory reads/writes)
 * remains a real, disclosed, deliberately deferred gap - see
 * ADR-0010's own Future Implications and am_cpu_raise_address_error's
 * own doc comment for the full scope boundary. am_cpu_reset's own
 * vector reads remain unchecked, unaffected by this Release.
 *
 * Params: cpu - must be initialized. Its pc selects the opcode fetched.
 *         memory - the Memory subsystem the opcode is fetched from and,
 *                  for write-direction handlers, written to. Non-const:
 *                  as of R0103, a large and growing fraction of
 *                  handlers (every MOVE/ADD/SUB write-direction form,
 *                  BSR) genuinely mutate Memory - the object behind
 *                  `memory` is never actually const at any real call
 *                  site, so every handler now receives it as such
 *                  directly, rather than each write-direction handler
 *                  locally discarding a `const` that no longer
 *                  describes reality (Manifest Sec 7.2, "No Magic":
 *                  an always-false type-level claim, repeated at every
 *                  write-direction call site via a cast, is exactly
 *                  the kind of undocumented-reason workaround the
 *                  principle flags). Must already be initialized.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT / AM_ERROR_NOT_INITIALIZED
 *          (propagated from the opcode fetch - see am_memory_read16),
 *          or AM_ERROR_OPCODE_NOT_IMPLEMENTED for any opcode matching
 *          neither table entry.
 */
am_status_t am_cpu_execute_instruction(am_cpu_t *cpu, am_memory_t *memory);

#endif /* AMINDS_AM_CPU_H */
