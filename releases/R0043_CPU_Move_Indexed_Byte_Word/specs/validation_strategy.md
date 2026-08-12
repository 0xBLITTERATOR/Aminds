# Technical Specification — Validation Strategy
Release: R0043_CPU_Move_Indexed_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 104 new checks,
1193 total in this suite), 32 tests per size (64 total):

- basic effective-address fetch with stale-upper-bits preservation
- dual index-size directed-contrast pairs (data-register and address-
  register index, each W-succeeds/L-fails), reapplied at each narrow
  width
- 8-bit displacement sign-extension, positive and negative
- a zero-index/zero-displacement test confirming collapse to plain
  indirect's own address (R0027)
- base register AND index register both left completely unchanged
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register isolation (`poison_registers`)
- A7 aliasing at FOUR call sites: base/user, base/supervisor,
  index/user, index/supervisor
- TWO distinct failure-point tests per size: extension-word read
  failing, and the extension word succeeding but the effective-address
  read failing
- misdecode regression against FIVE shapes per size: a still-
  unimplemented/MOVEA-shaped opcode, and FOUR non-collision proofs
  against R0027's plain indirect, R0031's postincrement, R0035's
  predecrement, and R0039's displacement byte/word read rows — the
  byte/word-size sibling set, distinct from R0041's/R0042's own
  `.L`-size sibling set
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates) show a diff.

Total checks freshly enumerated by direct per-suite execution: 3039
across all twenty suites (1193 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0043 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0043 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 41st consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read8`/`read16`
unchanged, no new Memory primitive needed.
