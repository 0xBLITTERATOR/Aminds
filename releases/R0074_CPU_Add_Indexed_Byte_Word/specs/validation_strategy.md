# Technical Specification — Validation Strategy
Release: R0074_CPU_Add_Indexed_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 60 new tests, 119
new checks, 1485 total checks in this suite), covering four new groups
(`ADD.B (d8,An,Xn),Dn`, `ADD.W (d8,An,Xn),Dn`, `ADD.B Dn,(d8,An,Xn)`,
`ADD.W Dn,(d8,An,Xn)`), each with:

- basic sum, destination upper-bits preservation (read direction) or
  sum written to Memory at the three-term-sum effective address (write
  direction, with a poison value at the base-alone address proving it
  is never touched)
- no auto-modify side effect confirmed for BOTH the base and index
  registers
- full isolation (`poison_registers`)
- N/Z boundaries, a four-quadrant V/C boundary matrix (split across
  the four groups rather than fully duplicated in each, since the
  arithmetic itself was already exhaustively proven at `.L` size),
  X mirrors C
- system byte unaffected
- A7-as-base AND A7-as-index, split across user mode (byte-direction
  groups) and supervisor mode (word-direction groups) to cover both
  privilege modes across the Release as a whole without duplicating
  every combination in every group
- failure-point tests (extension word; source/destination read; `pc`
  NOT advanced even though the extension word already succeeded)
- misdecode regression against the OTHER three siblings within this
  Release's own new opmode/ea-mode space, R0061's/R0062's own byte/
  word plain-indirect rows, R0072's/R0073's own `.L` indexed rows, and
  ADDA's own opmode-111 shape
- determinism

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the SIXTEENTH consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5411
across all twenty suites (1485 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0074 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0074 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read8`/`read16`/`write8`/`write16` unchanged,
all already existing since R0027/R0028.

## The property requiring hand-verification beyond automated testing

That neither A7 byte-size exception applies to Indexed addressing
(unlike postincrement/predecrement) was confirmed by direct inspection
of both new byte-sized handler bodies — neither calls
`postincrement_byte_amount` nor `predecrement_byte_amount`, since
Indexed has no auto-modify arithmetic of any kind for either the base
or the index register.

## No test-authoring bugs this time

All 60 new tests passed on the first full build/test run.
