# Technical Specification — Validation Strategy
Release: R0044_CPU_Move_Indexed_Write_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 110 new checks,
1303 total in this suite), 32 tests per size (64 total):

- basic effective-address store, reapplying the three-term sum on
  write-back
- dual index-size directed-contrast pairs on write-back (data-register
  and address-register index, each W-succeeds/L-fails), at both sizes
- 8-bit displacement sign-extension on write-back, at both sizes
- a zero-index/zero-displacement test confirming collapse to plain
  indirect's own write address (R0028)
- source register, base register, AND index register all left
  completely unchanged
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register/memory isolation (`poison_registers`)
- A7 aliasing at FOUR call sites, at both sizes
- TWO distinct failure-point tests per size: extension-word read
  failing, and the extension word succeeding but the effective-address
  WRITE failing
- misdecode regression against FIVE shapes per size: a still-
  unimplemented/MOVEA-shaped opcode, and FOUR non-collision proofs
  against R0028's plain indirect, R0032's postincrement, R0036's
  predecrement, and R0040's displacement byte/word write rows — the
  write-direction byte/word sibling set
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes.

Total checks freshly enumerated by direct per-suite execution: 3149
across all twenty suites (1303 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0044 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0044 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 42nd consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_write8`/`write16`
unchanged, no new Memory primitive needed.
