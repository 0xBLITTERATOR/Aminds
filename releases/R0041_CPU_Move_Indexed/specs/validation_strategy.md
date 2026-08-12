# Technical Specification — Validation Strategy
Release: R0041_CPU_Move_Indexed

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 52 new checks,
1034 total in this suite), 30 tests covering:

- basic effective-address fetch with the three-term sum
- dual index-size contrast pairs: data-register index at W size
  (succeeds, only low 16 bits sign-extended) directly contrasted
  against the SAME register at L size (deliberately fails — the full
  32-bit value lands out of Memory's own 1024-byte range), and the
  identical pair repeated for an address-register index
- 8-bit displacement sign-extension, positive and negative, at the
  full ±127/-128 practical range
- a zero-index/zero-displacement test confirming collapse to plain
  indirect's own address (R0025)
- base register AND index register both left completely unchanged
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register isolation (`poison_registers`), with the index
  register's own poisoned-then-overridden value explicitly checked to
  remain unchanged after the instruction
- A7 aliasing at FOUR distinct call sites: base register in user mode,
  base register in supervisor mode, index register in user mode, index
  register in supervisor mode — the last two are genuinely new
  coverage, not a repeat of R0025's own base-register-only precedent
- TWO distinct failure-point tests: the extension-word read failing,
  and the extension word succeeding but the effective-address read
  failing
- misdecode regression against FIVE shapes: a still-unimplemented
  source-mode-001 (An direct) shape, and FOUR non-collision proofs
  against R0025's plain indirect, R0029's postincrement, R0033's
  predecrement, and R0037's displacement `.L` read rows — the
  project's first four-sibling non-collision proof
- determinism, and a repeated-N-times test confirming `pc` advances by
  `4*N`

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c`, `am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`
(documentation/comment updates) show a diff.

Total checks freshly enumerated by direct per-suite execution: 2880
across all twenty suites (1034 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0041 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0041 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 39th consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_read16`/`read32`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

The brief-extension-word bit layout was cross-checked against TWO
independent sources (a web-search summary of the Motorola PRM's own
prose, and Musashi's own `m68ki_get_ea_ix` C source, specifically its
`CPU_TYPE_IS_010_LESS` branch) before any implementation code was
written - the same "don't trust a single source" discipline this
project has applied since R0016/R0023, now applied to a genuinely more
complex bit-field decode than any prior Release's own extension word.
