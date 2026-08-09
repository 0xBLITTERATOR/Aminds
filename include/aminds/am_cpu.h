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
 * CCR (X N Z V C) bit masks are deliberately not yet defined: no
 * instruction in this Release sets them (Manifest Sec 4.6 - avoid
 * speculative constants ahead of need). They are added when the
 * Release that decodes instructions needs them.
 */
#define AM_CPU_SR_TRACE      ((uint16_t)0x8000u)
#define AM_CPU_SR_SUPERVISOR ((uint16_t)0x2000u)
#define AM_CPU_SR_IPL_MASK   ((uint16_t)0x0700u)
#define AM_CPU_SR_IPL_SHIFT  8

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
 * MC68000 register file.
 *
 * `a` holds only A0-A6 (7 entries): A7 is not a physical register on
 * the MC68000, it is an alias for either `usp` or `ssp` below,
 * selected by the Supervisor bit (AM_CPU_SR_SUPERVISOR) in `sr`. No
 * am_cpu_get_a7()/am_cpu_set_a7() accessor exists yet: nothing in this
 * Release addresses A7 logically (the RESET sequence never touches
 * it - see reset_exception_sequence.md), so accessors now would be
 * unexercised, speculative surface (Manifest Sec 4.6, Roadmap Sec 10
 * "one architectural concept per Release"). They are added by the
 * Release that decodes instructions and genuinely needs them.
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
 * direct-call scope, unchanged, still exactly one caller), decodes it,
 * and if recognized, performs its documented effect and advances
 * cpu->pc past the opcode word (and any extension words that specific
 * instruction consumes - none, for the only instruction this Release
 * decodes: AM_CPU_OPCODE_NOP).
 *
 * This is a CPU-subsystem-local primitive, deliberately NOT wired into
 * am_machine_step - see ADR-0006. am_machine_step's meaning is still
 * deferred to the Machine Timing milestone (see am_machine.h,
 * releases/R0002_Machine_Skeleton/specs/execution_lifecycle.md); this
 * Release must not silently redefine it. am_machine.c/am_machine.h are
 * not modified by this Release.
 *
 * Only opcode 0x4E71 (AM_CPU_OPCODE_NOP) is currently decoded. Any
 * other opcode is fetched, recognized as unimplemented, and rejected
 * via AM_ERROR_OPCODE_NOT_IMPLEMENTED - not the real MC68000 Illegal
 * Instruction exception (vector 4): most rejected opcodes are legally
 * defined 68000 instructions Aminds has simply not decoded yet, not
 * architecturally illegal ones (Manifest Sec 20.2, Sec 4.2). On
 * rejection, cpu is left completely unmodified - pc is NOT advanced -
 * mirroring the non-partial-update discipline am_cpu_reset already
 * established.
 *
 * No odd-address (alignment) check is performed on cpu->pc before the
 * opcode fetch - this extends the same deliberately deferred gap
 * documented for am_cpu_reset's vector reads into the now-live,
 * repeatedly-exercised fetch path. See
 * releases/R0004_CPU_Instruction_Cycle/specs/cpu_instruction_cycle.md,
 * "Known Architectural Gaps".
 *
 * Params: cpu - must be initialized. Its pc selects the opcode fetched.
 *         memory - the Memory subsystem the opcode is fetched from.
 *                  const: NOP performs no memory write; this changes
 *                  when a real memory-writing instruction is added.
 *                  Must already be initialized.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT / AM_ERROR_NOT_INITIALIZED
 *          (propagated from the opcode fetch - see am_memory_read16),
 *          or AM_ERROR_OPCODE_NOT_IMPLEMENTED for any opcode other
 *          than AM_CPU_OPCODE_NOP.
 */
am_status_t am_cpu_execute_instruction(am_cpu_t *cpu, const am_memory_t *memory);

#endif /* AMINDS_AM_CPU_H */
