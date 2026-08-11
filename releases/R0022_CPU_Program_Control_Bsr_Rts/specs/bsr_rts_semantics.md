# Technical Specification — BSR, RTS Semantics
Release: R0022_CPU_Program_Control_Bsr_Rts

## Objective
Derive BSR's and RTS's encoding and stack-pointer effects precisely,
resolve the A7-aliasing accessor design, and give the full account of
the three planned regression corrections this Release makes, per
Manifest Sec 4.2.

## Encoding

```
BSR: 0110 0001 dddddddd   (top byte 0x61, same shape as BRA/Bcc)
RTS: 0100 1110 0111 0101  (fixed single-word opcode, 0x4E75)
```

`AM_CPU_OPCODE_BSR_MASK = 0xFF00`, `MATCH = 0x6100` - the same shape
R0020's `BRA` and R0021's fourteen `Bcc` rows use. `AM_CPU_OPCODE_RTS_MASK
= 0xFFFF`, `MATCH = 0x4E75` - the same "exact match, no operand
fields" shape NOP (`0x4E71`) already established in R0004; the two
values are simply different exact opcodes with no possible overlap.

## BSR reuses BRA's own PC-relative mechanism exactly

Base address, byte-vs-word-extension displacement rule: identical to
BRA's own (R0020) and Bcc's own (R0021) - `base = opcode address + 2`,
regardless of displacement form. Confirmed via direct fetch: "the
address of the instruction word plus two... Program execution then
continues at location (PC) + displacement."

## The pushed return address

Confirmed via direct fetch: "the address of the opcode following the
BSR is saved on the stack." This is **exactly** the same address
Bcc's own not-taken path computes (R0021): `base` for the byte form,
`base + 2` for the word form (accounting for the extension word's own
two bytes). `handle_bsr` computes `return_address` using this same
formula, independently re-derived rather than sharing code with
`resolve_conditional_branch` - see "Deliberate duplication" below.

## Full 32 bits pushed, not 24

Real MC68000 silicon exposes only a 24-bit external address bus; the
pushed return address's top byte is typically unused/undefined on
real hardware, though the ISA still describes the stack slot as a full
32-bit push. Aminds pushes and pops the **full** `uint32_t` value with
no 24-bit masking, consistent with `pc` and every other register in
this project already being represented as a full 32-bit value with no
24-bit truncation anywhere - not a new gap, the same choice already
made throughout since R0003.

## `am_cpu_get_a7` / `am_cpu_set_a7`

Resolves the A7 register-file alias (Motorola MC68000 Family
Programmer's Reference Manual): A7 is `ssp` when the Supervisor bit
(`AM_CPU_SR_SUPERVISOR`) is set, `usp` otherwise - the standard
MC68000 dual-stack-pointer model. Deliberately made **public**
(matching the exact naming, `am_cpu_get_a7`/`am_cpu_set_a7`, a past
Release's own comment pre-named when deferring them), with the same
NULL/uninitialized validation and `am_status_t`-plus-out-parameter
convention every other public function in this module already uses
(`am_cpu_dump_state`, `am_cpu_reset`) - not a bare accessor skipping
validation, which would have been inconsistent with this project's own
established public-API defensiveness.

**Why public, not a private `am_cpu.c` helper** (the category
`set_nz_flags` and `resolve_conditional_branch` both belong to): A7's
aliasing is a fact about the *public* `am_cpu_t` register-file model
itself - the same category of fact `am_cpu_dump_state` already
surfaces for the rest of the register file - not an internal
computation convenience specific to one or two handlers.

## Ordering: commit only after the Memory access succeeds

Both handlers compute everything they need, attempt the Memory
access, and only THEN write to any `cpu` field:

- **BSR**: computes `base`, `return_address`, `branch_target`, and the
  new A7 value (`old_a7 - 4`) - all as local variables - then attempts
  `am_memory_write32`. Only on success does it call `am_cpu_set_a7`
  and set `cpu->pc`. A failed push (e.g. `usp`/`ssp` too small,
  underflowing to an out-of-range address) leaves `cpu` byte-for-byte
  identical to before the call - verified via full `memcmp`, not just
  a `pc`-unchanged check.
- **RTS**: reads the current A7, attempts `am_memory_read32` at that
  address, and only on success calls `am_cpu_set_a7(old_a7 + 4)` and
  sets `cpu->pc`. A failed pop leaves `cpu` fully unchanged the same
  way.

This is the same non-partial-update discipline every prior
failure/rejection path has honored since R0004, now applied across a
*sequence* of two operations (resolve A7, then access Memory) rather
than a single opcode-fetch-then-dispatch step.

## The first handler-initiated Memory WRITE - confirmed, not merely
assumed, to fit ADR-0005's existing boundary

`am_memory_write32`'s own doc comment (written in R0003) already
anticipated this moment precisely: "Exists so callers outside this
module (tests, and **later real store instructions**) can place
values into memory without reaching into `memory->data` directly."
ADR-0005's own decision text is phrased around *reading* specifically
(R0003's own scope, RESET only reads), but its underlying rationale -
arbitration is only needed when more than one actor contends for
Memory, and there is still only the CPU - applies identically
regardless of read/write direction. No new ADR; this reasoning is
restated explicitly in `docs/README.md` rather than left as a silent
assumption, given how much more consequential a WRITE path is than a
read one (a wrong write path can corrupt state a read path never could).

## The five-part correction, spanning eighteen Releases

`test_cpu_bra.c`'s and `test_cpu_bcc.c`'s own `OPCODE_BSR_SHAPE`
(`0x6100`) regression tests are both corrected in place: same names,
same constant, new assertions confirming BSR's own real push-and-branch
effect (not merely "no longer NOT_IMPLEMENTED").

`test_cpu_instruction_cycle.c`'s own `TEST_OPCODE_RTS` (`0x4E75`) is a
different sub-case worth stating precisely: unlike every prior
occurrence of this pattern, that test's own *purpose* ("prove an
unimplemented opcode is atomically rejected") was never actually about
RTS specifically - RTS was merely a convenient, stable example of "a
real, legally-defined 68000 instruction Aminds hasn't decoded yet."
Since RTS is now decoded, the constant and test are updated to use a
different still-genuinely-unimplemented opcode (`TRAP #0`, `0x4E40` -
exception/trap handling is a much later milestone than CPU
Architecture's own remaining scope) rather than asserting a now-false
claim about RTS. This is the session's first correction reaching all
the way back to R0004 - eighteen Releases - demonstrating the same
discipline holds regardless of how old the originating file is.

## What remains deferred

DBcc, Scc; JMP, JSR (full effective-address modes - a different
mechanism entirely); RTE, RTD; any memory-addressing-mode form of
anything; odd-`pc`/odd-stack-address Address Error checking.
