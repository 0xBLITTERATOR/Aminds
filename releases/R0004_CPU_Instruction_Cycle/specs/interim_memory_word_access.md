# Technical Specification — Interim Memory Word Access
Release: R0004_CPU_Instruction_Cycle

## Objective
Define why `am_memory_read16`/`am_memory_write16` are introduced, and
their relationship to R0003's existing 32-bit pair.

## Why word-sized accessors are needed

Every MC68000 opcode word is exactly 16 bits. `am_cpu_execute_instruction`
must fetch a 16-bit value at `cpu->pc` to decode it. R0003 only
introduced `am_memory_read32`/`write32` (needed for the 32-bit RESET
vector reads) — no 16-bit accessor existed before this Release.

## Signatures

```c
am_status_t am_memory_read16(const am_memory_t *memory, uint32_t address,
                              uint16_t *out_value);
am_status_t am_memory_write16(am_memory_t *memory, uint32_t address,
                               uint16_t value);
```

Same big-endian byte order (MSB at the lowest address, built via
explicit shifts — never `memcpy`/pointer-cast) and the same
overflow-safe bounds-checking pattern (`address + 2u < address ||
address + 2u > AM_MEMORY_INTERIM_SIZE`) as the existing 32-bit pair.

## Why `write16` exists despite nothing in this Release calling it

`am_cpu_execute_instruction` never calls `am_memory_write16` — NOP has
no operand to write. `write16` is added purely for test-seeding
symmetry with `read16`, for the identical reason R0003 added
`am_memory_write32`: it lets `tests/machine/test_cpu_instruction_cycle.c`
place a 16-bit opcode into memory through Memory's own owned accessor,
without reaching into `memory->data` directly (State Ownership,
Manifest Sec 15.6).

## Odd-address behavior

Unchanged posture from the 32-bit pair: no odd-address (alignment)
check is performed. See `cpu_instruction_cycle.md`, "Known
Architectural Gaps", for the full reasoning — this was explicitly
re-evaluated (not merely carried over unexamined) during this
Release's planning, and reaffirmed as deferred.
