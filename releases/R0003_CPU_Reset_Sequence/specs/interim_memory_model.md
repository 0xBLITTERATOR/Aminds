# Technical Specification — Interim Memory Model
Release: R0003_CPU_Reset_Sequence

## Objective
Define the minimal real Memory backing store this Release introduces,
and draw a clear line between it and the historical Amiga memory
architecture, which remains a future Release's responsibility.

## Backing store

```c
#define AM_MEMORY_INTERIM_SIZE 1024u

typedef struct am_memory {
    int initialized;
    unsigned char data[AM_MEMORY_INTERIM_SIZE];
} am_memory_t;
```

`AM_MEMORY_INTERIM_SIZE` is 1024 bytes — chosen deliberately to match
the real MC68000 exception vector table exactly: 256 vectors × 4 bytes
= 1024 bytes, spanning addresses `0x000000`-`0x0003FF`. This gives the
interim size a historical grounding rather than being an arbitrary
placeholder number.

**This Release uses only 2 of those 256 vector slots** — the initial
SSP at address 0 and the initial PC at address 4 (see
`reset_exception_sequence.md`). The general vector-table-driven
exception mechanism (vectors 2-255, covering bus error, address error,
illegal instruction, interrupts, traps, etc.) is not implemented. The
size should not be read as a claim that R0003 implements the vector
table — only that it reserves exactly the right amount of space for
the Release that eventually does.

## What this is explicitly NOT

This is not the historical Amiga memory map. It has no Chip RAM
region, no ROM/Kickstart overlay, no custom-chip register range, no
address decoding of any kind beyond a flat bounds check. That is the
Memory System milestone's responsibility (Roadmap Sec 8), and remains
entirely out of scope here. This backing store exists solely so
`am_cpu_reset` has real memory to read from, for Host-Side testing.

## Byte order

`am_memory_read32`/`am_memory_write32` operate in big-endian byte
order (most significant byte at the lowest address), matching the real
MC68000 bus. Both functions build/decompose the 32-bit value with
explicit bit shifts — never `memcpy` or a pointer cast — so the host
machine's native endianness can never leak into a value that is
supposed to model a big-endian processor's bus (Manifest Sec 4.3.1:
accuracy is a documented requirement, not a style preference).
`tests/machine/test_cpu_reset.c`'s
`test_memory_read_write_roundtrip` verifies the individual stored
bytes, not just round-trip equality, specifically because a
native-endianness bug would still pass a naive round-trip check.

## Bounds checking

Both accessors reject an access whose 4-byte span would exceed
`AM_MEMORY_INTERIM_SIZE`, returning `AM_ERROR_INVALID_ARGUMENT`. No
odd-address check is performed — see `reset_exception_sequence.md`,
"Known Architectural Gaps".
