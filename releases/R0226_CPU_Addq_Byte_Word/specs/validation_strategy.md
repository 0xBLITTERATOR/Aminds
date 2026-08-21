# Technical Specification — Validation Strategy
Release: R0226_CPU_Addq_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_addq.c` extended with 51 new checks (95 total)
- same dependency-free `[PASS]`/`[FAIL]` style as every prior suite:

- returns OK, advances PC by 2, no extension words, at both sizes;
- basic sum correctness AND stale-upper-bits preservation (24 bits for
  byte, 16 bits for word) - a genuinely new check R0225's own `.L`
  suite had no equivalent for (nothing is "stale" at full width);
- the quick-data field's "0 means 8" encoding rule, at both sizes;
- register-field extraction/isolation (`poison_registers`), at both
  sizes;
- N/Z at result-sign/zero boundaries, at each width's own sign bit;
- V boundary facts at each width (positive overflow, wrap-no-overflow)
  plus the re-confirmed "V and C never both set" sweep, at each width's
  own tightest boundary;
- X mirrors C, at both sizes;
- system byte unaffected, at both sizes;
- misdecode regressions: an ADDQ-to-An-shaped BYTE opcode (mode 001,
  size 00 - reserved/illegal) does NOT match; the genuine ADDQ-to-An
  WORD form (mode 001, size 01) does NOT match; SUBQ.B/W-shaped
  opcodes (bit 8 set) do NOT match;
- a size-field discrimination test confirming ADDQ.B/W/L each touch
  only their own width;
- determinism / repeated-execution reproducibility, at both sizes;
- TWO updated regressions (planned, Gate-0-anticipated): the R0225
  opcodes `0x5200`/`0x5240` are no longer `AM_ERROR_OPCODE_NOT_IMPLEMENTED`
  - they now assert ADDQ.B's/ADDQ.W's own real effect.

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

Every pre-R0226 test file requires **zero source edits** - verified
via `git diff --stat` showing no changes. `test_cpu_addq.c` is
extended in place (not forked), matching `test_cpu_add.c`'s own
R0010→R0013 precedent.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0226 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`, and `CMakeLists.txt`.

## Boundary-value hand verification

The byte/word V/C reachability arguments in `addq_semantics_bw.md`
were independently re-derived by hand during Gate 4, then proven
programmatically by the two new boundary-sweep regression tests, one
per size, not just assumed to carry over from R0225's own `.L`-size
finding.
