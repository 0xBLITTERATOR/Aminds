/*
 * am_memory.h
 *
 * Memory subsystem boundary. R0002 - Machine Skeleton established this
 * as an architectural placeholder. R0003 - CPU Reset Sequence gives it
 * an interim, minimal real backing store: a flat, byte-addressable
 * array, sized to match the real MC68000 exception vector table
 * (256 vectors x 4 bytes = 1024 bytes, addresses 0x000000-0x0003FF),
 * so the size is historically grounded rather than arbitrary. R0003
 * itself only reads two of those 256 vector slots (initial SSP at
 * address 0, initial PC at address 4) - the general vector-table-driven
 * exception mechanism, and the historical Amiga Chip RAM / address map,
 * both remain out of scope until later Releases (see
 * specs/interim_memory_model.md under
 * releases/R0003_CPU_Reset_Sequence/).
 *
 * Per ADR-0005, the CPU calls am_memory_read32() directly (no Machine
 * Bus yet). Per the Manifest's State Ownership Principle (Sec 15.6),
 * am_memory_t is the sole owner of its backing store - callers must
 * never reach into the `data` field directly.
 */
#ifndef AMINDS_AM_MEMORY_H
#define AMINDS_AM_MEMORY_H

#include <stddef.h>
#include <stdint.h>
#include "aminds/am_status.h"

/*
 * Interim backing store size. Matches the real MC68000 exception vector
 * table exactly (256 vectors x 4 bytes), not the historical Amiga Chip
 * RAM map - see the header comment above and
 * specs/interim_memory_model.md.
 */
#define AM_MEMORY_INTERIM_SIZE 1024u

typedef struct am_memory {
    int initialized;
    unsigned char data[AM_MEMORY_INTERIM_SIZE];
} am_memory_t;

/* Initializes memory to a deterministic default state (all bytes 0). */
am_status_t am_memory_init(am_memory_t *memory);

/* Resets memory to its defined reset state. Idempotent. */
am_status_t am_memory_reset(am_memory_t *memory);

/*
 * Reads a 32-bit big-endian value (MC68000 byte order: most
 * significant byte at the lowest address) starting at address.
 *
 * No odd-address (alignment) check is performed. Real MC68000 hardware
 * raises an Address Error exception on a word/long access to an odd
 * address; this is a known, deliberately deferred gap - see the
 * "Known Architectural Gaps" section of
 * releases/R0003_CPU_Reset_Sequence/specs/reset_exception_sequence.md.
 * It is deferred, not silently dropped, until bus/exception handling
 * exists.
 *
 * Params: memory - must be initialized.
 *         address - byte offset; address+4 must not exceed
 *                   AM_MEMORY_INTERIM_SIZE.
 *         out_value - receives the value on AM_OK. Unmodified otherwise.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL pointer, or address
 *          out of range), AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_memory_read32(const am_memory_t *memory, uint32_t address,
                              uint32_t *out_value);

/*
 * Writes a 32-bit big-endian value at address. Exists so callers
 * outside this module (tests, and later real store instructions) can
 * place values into memory without reaching into memory->data
 * directly, per the Manifest's State Ownership Principle (Sec 15.6).
 * Not used by am_cpu_reset itself - RESET only reads.
 *
 * Same address-range and odd-address behavior as am_memory_read32.
 */
am_status_t am_memory_write32(am_memory_t *memory, uint32_t address,
                               uint32_t value);

/*
 * Reads a 16-bit big-endian value (MC68000 byte order) starting at
 * address. Introduced in R0004 - CPU Instruction Cycle: MC68000
 * opcode fetch is always word-sized. Same bounds-checking and
 * deliberately-deferred odd-address posture as am_memory_read32 - see
 * its doc comment and
 * releases/R0004_CPU_Instruction_Cycle/specs/cpu_instruction_cycle.md,
 * "Known Architectural Gaps".
 *
 * Params: memory - must be initialized.
 *         address - byte offset; address+2 must not exceed
 *                   AM_MEMORY_INTERIM_SIZE.
 *         out_value - receives the value on AM_OK. Unmodified otherwise.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL pointer, or address
 *          out of range), AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_memory_read16(const am_memory_t *memory, uint32_t address,
                              uint16_t *out_value);

/*
 * Writes a 16-bit big-endian value at address. Exists purely for test
 * seeding symmetry with am_memory_read16 (State Ownership, Manifest
 * Sec 15.6), mirroring why am_memory_write32 exists. Not called by
 * am_cpu_execute_instruction itself - R0004's only decoded
 * instruction (NOP) has no operand to write.
 *
 * Same address-range and odd-address behavior as am_memory_read16.
 */
am_status_t am_memory_write16(am_memory_t *memory, uint32_t address,
                               uint16_t value);

/*
 * Reads an 8-bit value at address. Introduced in R0027 - CPU Move
 * (MOVE.B (An),Dn): the project's first byte-granular memory access -
 * every prior instruction touching Memory (opcode/extension-word
 * fetch, MOVE.L (An),Dn/Dn,(An)) only ever read or wrote 16 or 32 bits
 * at a time. A single byte has no endianness of its own, so unlike
 * am_memory_read16/read32 there is no byte-order composition to
 * perform - this is a direct array read behind the bounds check.
 *
 * Params: memory - must be initialized.
 *         address - byte offset; must not exceed
 *                   AM_MEMORY_INTERIM_SIZE - 1.
 *         out_value - receives the value on AM_OK. Unmodified otherwise.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT (NULL pointer, or address
 *          out of range), AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_memory_read8(const am_memory_t *memory, uint32_t address,
                             uint8_t *out_value);

/*
 * Writes an 8-bit value at address. Originally added purely for
 * test-seeding symmetry with am_memory_read8 (State Ownership,
 * Manifest Sec 15.6), mirroring why am_memory_write16 and
 * am_memory_write32 exist - R0027 only read a byte from Memory, it
 * did not write one. R0309's own MOVEP.W/.L handlers are the first
 * CPU handlers to call this directly, for MOVEP's own genuinely
 * byte-interleaved transfer (each byte of a register occupies its
 * own separate, non-contiguous Memory location) - every prior byte-
 * sized write in this codebase wrote a byte as part of a wider
 * partial-width register update, never a standalone byte-granular
 * Memory write.
 *
 * Same address-range behavior as am_memory_read8.
 */
am_status_t am_memory_write8(am_memory_t *memory, uint32_t address,
                              uint8_t value);

#endif /* AMINDS_AM_MEMORY_H */
