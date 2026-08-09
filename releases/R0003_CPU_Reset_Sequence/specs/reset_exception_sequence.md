# Technical Specification — RESET Exception Sequence
Release: R0003_CPU_Reset_Sequence

## Objective
Define the documented MC68000 RESET behavior this Release implements,
and what it deliberately does not yet implement.

## Why RESET can be implemented before general exception handling exists

Every MC68000 exception except RESET is vector-table-driven: the
processor computes a vector number, fetches a handler address from
`vector_number * 4` in memory, and jumps there. RESET is the one
exception that is hardwired instead: it always reads the initial
Supervisor Stack Pointer from address `0x00000000` and the initial
Program Counter from address `0x00000004`, unconditionally. This is
why RESET — and only RESET — can be implemented correctly without
building the general vector-table exception mechanism, which remains
out of scope for this Release (see the parent Release Document,
Section 4, "Excluded").

## Sequence

Source: Motorola MC68000 Family Programmer's Reference Manual —
Authorized Technical Ground Truth per Manifest Sec 4.3.1.

1. Read a 32-bit big-endian value from address `0x00000000` → initial
   SSP.
2. Read a 32-bit big-endian value from address `0x00000004` → initial
   PC.
3. Set `SR = 0x2700`: Supervisor bit set (`S=1`), Trace bit clear
   (`T=0`), interrupt priority mask set to 7 (all interrupts masked).

Both reads are performed into local variables before any field of
`am_cpu_t` is modified. If either read fails (invalid/uninitialized
memory), `am_cpu_reset` returns the failure immediately and `am_cpu_t`
is left completely unmodified — RESET either fully succeeds or has no
effect, never a partial one.

## What RESET does not touch

D0-D7, A0-A6 and USP are left unmodified by RESET. This matches real
MC68000 hardware: RESET only defines SSP, PC and SR; every other
register retains whatever value it held before RESET (in R0003's case,
whatever `am_cpu_init` set it to — all zero).

## Known Architectural Gaps

- **Odd-address (alignment) checking.** Real MC68000 hardware raises
  an Address Error exception on a word/long access to an odd address.
  `am_memory_read32`/`am_memory_write32` in this Release perform no
  such check. This is a deliberate, conscious gap, not an oversight:
  a real Address Error requires a real exception/vector-table
  mechanism to report through, which is out of scope for this
  Release (see "Why RESET can be implemented..." above). It will be
  implemented when bus/exception handling is introduced, in a future
  Release.
- **Bus cycle timing.** The real RESET sequence takes a defined number
  of clock cycles on real hardware. This Release reproduces only its
  correct end state (Functional Accuracy — see
  `accuracy_classification.md`), not its cycle-by-cycle timing.
