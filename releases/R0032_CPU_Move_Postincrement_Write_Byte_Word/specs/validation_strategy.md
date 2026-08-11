# Technical Specification — Validation Strategy
Release: R0032_CPU_Move_Postincrement_Write_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 76 new checks,
509 total in this suite), 17 tests per size (34 total), mirroring
R0030's own write-side structure combined with R0031's own contrast-
based A7 test design:

- basic store correctness at each size, using a NON-A7 register to
  establish the baseline increment amount explicitly
- source register proven unchanged; N/Z boundaries; V/C
  unconditionally cleared; X unaffected both states; system byte
  unaffected
- full register-and-memory isolation, the destination address
  register's own post-increment value explicitly checked at each size
- **the A7 byte-size exception on write-back**, verified in BOTH user
  mode and supervisor mode, directly contrasted against a non-A7
  register's own ordinary increment within the same suite; word-size
  A7 write-back confirmed to be the SAME increment any other register
  gets
- a failed Memory write (out-of-range address), confirmed via full
  `memcmp` to leave BOTH `cpu` AND `memory` completely unmodified,
  INCLUDING the address register (not incremented on failure), at
  each size
- misdecode regression at each size: a MOVEA-shaped opcode and a proof
  that R0028's own already-real sibling opcode continues to decode
  correctly
- determinism, and a dedicated "walks through memory" test at each
  size writing four sequential values via the same address register

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff.

Total checks freshly enumerated by direct per-suite execution: 2355
across all twenty suites (509 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0032 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0032 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 30th consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_write8`/`write16`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

No new correctness-critical property is introduced by this Release
(see `specs/accuracy_classification.md`) - the properties this Release
depends on (`postincrement_byte_amount`'s own A7-only scoping,
`read_address_register`/`write_address_register`'s own A7 resolution,
`am_memory_write8`/`write16`'s bounds-check-before-write ordering)
were each already hand-verified during R0025's, R0029's, R0027's, and
R0031's own Gate 4 work respectively. This Release's own Gate 4 work
instead hand-traced the REUSE itself: confirming
`handle_move_b_dn_pi`'s own source calls `postincrement_byte_amount`
with the DESTINATION register field (bits 11-9), not the source field
(bits 2-0) it happened to be called with at the original R0031 call
site - a plausible copy-paste risk when reusing a helper across a
source-side/destination-side role swap.
