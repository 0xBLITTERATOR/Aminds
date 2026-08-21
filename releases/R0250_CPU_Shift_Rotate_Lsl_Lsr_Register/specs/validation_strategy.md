# Technical Specification — Validation Strategy
Release: R0250_CPU_Shift_Rotate_Lsl_Lsr_Register

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Two files EXTENDED IN PLACE (not forked), same dependency-free
`[PASS]`/`[FAIL]` style as every prior suite:

- `tests/machine/test_cpu_lsl.c` — 23 new checks across 10 new tests:
  returns OK/`pc += 2`; `count == 0` leaves the destination completely
  unchanged with `X` proven untouched; `count == 32` collapses the
  result with `C`/`X` from bit 0, and `V` proven STILL clear (contrast
  against ASL's own R0249 finding, which would set V there); `count >
  32` clears `C`/`X` unconditionally; count-register masking to 6
  bits; the same-register (`LSL.L D3,D3`) read-before-write proof;
  register-field isolation; system-byte isolation; a double
  non-collision regression; determinism.
- `tests/machine/test_cpu_lsr.c` — 23 new checks across 10 new tests:
  mirrors LSL's own battery, substituting the genuinely different
  `count > 32` behavior (`C`/`X` clear unconditionally past `count ==
  32`, directly contrasted against ASR's own R0249 finding where the
  sign governs every count `>= 32` alike).

46 new checks total across 20 new tests. NULL/uninitialized-argument
handling not duplicated - already fully covered by
`test_cpu_instruction_cycle.c`.

## Result-value formulas independently verified before any test was written

The same standalone 1152-case numeric cross-check methodology R0249
established (see `lsl_lsr_register_semantics.md`) - zero mismatches
across all 64 possible count values, 9 operand patterns, and both
directions.

## Gate 0 research extended beyond this Release's own scope, to justify NOT batching further

Before committing to a two-mnemonic scope (LSL/LSR only, not all six
remaining register-count mnemonics), Musashi's own `rol,32,r`/
`ror,32,r`/`roxl,32,r`/`roxr,32,r` handlers were also read, confirming
those four mnemonics use a genuinely different branch architecture
(see `lsl_lsr_register_semantics.md`'s own dedicated section) and
should NOT be batched into this Release even though the Optimization
Protocol favors aggressive batching once a pattern is proven - the
pattern proven by R0249 does not extend to ROL/ROR/ROXL/ROXR.

## Address planning

No Memory access exists in either handler, so there is no
opcode/data address-collision risk this Release - every new test
address was chosen from a fresh sequential range (`0x0C0-0x170` for
LSL, `0x0D0-0x170` for LSR) continuing directly from each file's own
existing quick-count test addresses, for consistency with every prior
Release's own discipline.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0250 test file OTHER than `test_cpu_lsl.c`/`test_cpu_lsr.c`
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0250 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_lsl`/`test_cpu_lsr` are extended in place, not forked — only
the `verify` target's own descriptive echo strings were updated to
mention both quick-count and register-count forms.
