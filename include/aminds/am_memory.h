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
 *
 * R0352 - Machine Timing: The Timed Bus Path wires that direct call to
 * the machine's clock (ADR-0015, Decisions 2 and 3). Memory now has TWO
 * access paths over ONE backing store:
 *
 *   - THE SIX ACCESSORS BELOW ARE THE CPU'S BUS-CYCLE PATH. With a bus
 *     attached, each of them obtains a grant from the Machine Bus for
 *     every 16-bit bus cycle it performs, and machine time advances
 *     accordingly. With no bus attached - NULL, the zero-init value -
 *     they behave exactly as they did before R0352, which is the bench
 *     posture every subsystem-alone test suite uses.
 *   - THE am_memory_storage_* SEXTET IS THE UNTIMED PATH. Byte-identical
 *     to the bench behaviour of the six accessors, and it NEVER consults
 *     the bus. Its users are DMA participants (whose slot the arbiter
 *     has already granted when it scheduled them), composed-machine test
 *     seeding, and observation (Manifest Sec 15.7). That it cannot
 *     re-enter the bus is also what breaks the Memory -> Bus -> Chipset
 *     -> Memory call cycle (ADR-0015 Alternative E3).
 *
 * THE CONST CONTRACT, stated rather than left as an idiom (ADR-0015
 * Decision 2, obligation (b)):
 *
 *   `const am_memory_t *` promises THE STORAGE IS NOT MODIFIED. It has
 *   never promised that MACHINE TIME STANDS STILL.
 *
 * A CPU read is a machine event: it occupies a bus slot and costs
 * colour clocks whether or not it changes a byte. C's const-qualification
 * of a pointer MEMBER protects the pointer, not the pointee, so the bus
 * reachable through a `const am_memory_t *` is fully usable while
 * `data` remains fully protected - and that protection is doing real
 * work in the ~48 suites whose snapshot comparisons depend on it.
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

/*
 * Forward declaration ONLY (ADR-0015 Alternative E3): am_memory.h does
 * not include am_bus.h, and am_bus.h does not include am_memory.h, so
 * there is no cycle at type level. Only am_memory.c, which must call
 * the bus, includes the bus header.
 */
struct am_bus;

typedef struct am_memory {
    int initialized;
    /*
     * The Machine Bus this memory's timed path consults, or NULL.
     *
     * NULL - the zero-init value - IS the bench posture: no bus, no
     * timing, behaviour byte-identical to R0351's. A composed machine
     * has this set from am_machine_init onward and never unset; there
     * is no detach operation, because a machine that lost its bus would
     * be a machine outside historical time with nothing to say so.
     *
     * Wiring, not state (ADR-0015 Decision 8): set once, survives
     * am_memory_reset, and excluded from cross-instance state
     * comparisons whose helpers assert its topology instead.
     */
    struct am_bus *bus;
    unsigned char data[AM_MEMORY_INTERIM_SIZE];
} am_memory_t;

/* Initializes memory to a deterministic default state (all bytes 0). */
am_status_t am_memory_init(am_memory_t *memory);

/*
 * Resets memory to its defined reset state. Idempotent.
 *
 * Preserves BOTH the backing store's contents (RAM survives a CPU
 * reset on real hardware) and the bus attachment (wiring survives
 * reset - ADR-0015 Decision 9).
 */
am_status_t am_memory_reset(am_memory_t *memory);

/*
 * Attaches a Machine Bus, turning the six accessors below into the
 * CPU's timed bus-cycle path (ADR-0015 Decision 2).
 *
 * ALL WIRING IS PERFORMED BY am_machine_init, AND BY NOTHING ELSE
 * (ADR-0015 Decision 1) - am_machine_init is the one component that
 * already sees every subsystem, so making it the only wiring site is
 * what keeps the dependency graph acyclic and inspectable.
 *
 * Params: memory - must be initialized. bus - must be non-NULL;
 *         detaching is not an operation this model has.
 * Returns: AM_OK, AM_ERROR_INVALID_ARGUMENT, AM_ERROR_NOT_INITIALIZED.
 */
am_status_t am_memory_attach_bus(am_memory_t *memory, struct am_bus *bus);

/*
 * THE SIX ACCESSORS BELOW ARE THE CPU'S BUS-CYCLE PATH (ADR-0015
 * Decision 3). What that adds to each of them, when a bus is attached:
 *
 *   - ALL of the accessor's existing validation - null, initialized,
 *     range - completes BEFORE its first bus cycle. A rejected access
 *     therefore advances no machine time, and a partially transferred
 *     access is impossible by construction (accessor atomicity,
 *     ADR-0015 Decision 2).
 *   - Byte and word accesses are ONE bus cycle. A 32-bit access is TWO
 *     bus cycles, LOW ADDRESS (the high-order word) FIRST, each
 *     obtaining its own grant and performing its own 16-bit transfer at
 *     that grant. The layout is transcribed from the M68000 User's
 *     Manual Section 2; the ascending-address ORDER is a stated-
 *     reasoning inference from the same section's normative text ("the
 *     second word of that operand is located at address n+2") read with
 *     Figure 2-6's declared purpose, not a bare transcription. Two
 *     grants rather than one deliberately declines to invent atomicity
 *     the hardware does not have: a future DMA write landing between
 *     the two word cycles must be visible to the second.
 *   - If a bus cycle cannot be granted, the accessor propagates that
 *     status immediately and performs NO storage transfer for that
 *     cycle. For a 32-bit access whose SECOND cycle fails, the first
 *     word has already been transferred - which is the honest
 *     consequence of each cycle transferring at its own grant, not a
 *     defect.
 *
 * With no bus attached every one of them behaves exactly as it did
 * before R0352.
 */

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

/*
 * The untimed storage path (ADR-0015 Decision 3): six functions that
 * are byte-identical to the BENCH behaviour of the six accessors above
 * - same bounds, same byte order, same status codes - and that NEVER
 * consult the bus, whether one is attached or not.
 *
 * They exist because three real callers must reach storage WITHOUT
 * asking for a bus slot:
 *
 *   - DMA participants, when they exist: the arbiter that scheduled a
 *     participant has already granted its slot, so re-requesting one
 *     would charge the same cycle twice;
 *   - composed-machine test seeding: preparing a machine's memory is
 *     not something the machine's clock should measure;
 *   - observation (Manifest Sec 15.7): reading state to check it must
 *     not change the state being checked.
 *
 * It is also the structural half of ADR-0015 Alternative E3: a path
 * that cannot re-enter the bus is what makes Memory -> Bus -> Chipset
 * -> Memory impossible. `am_cpu.c` contains ZERO calls to this sextet -
 * every CPU access is a timed one - and that is enforced by
 * tests/check_bus_discipline.sh rather than by convention.
 *
 * Same parameters, same bounds and the same return codes as their
 * timed counterparts above.
 */
am_status_t am_memory_storage_read8(const am_memory_t *memory, uint32_t address,
                                     uint8_t *out_value);
am_status_t am_memory_storage_read16(const am_memory_t *memory, uint32_t address,
                                      uint16_t *out_value);
am_status_t am_memory_storage_read32(const am_memory_t *memory, uint32_t address,
                                      uint32_t *out_value);
am_status_t am_memory_storage_write8(am_memory_t *memory, uint32_t address,
                                      uint8_t value);
am_status_t am_memory_storage_write16(am_memory_t *memory, uint32_t address,
                                       uint16_t value);
am_status_t am_memory_storage_write32(am_memory_t *memory, uint32_t address,
                                       uint32_t value);

#endif /* AMINDS_AM_MEMORY_H */
