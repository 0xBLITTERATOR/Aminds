# Technical Specification — Validation Strategy
Release: R0249_CPU_Shift_Rotate_Asl_Asr_Register

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Two files EXTENDED IN PLACE (not forked), same dependency-free
`[PASS]`/`[FAIL]` style as every prior suite:

- `tests/machine/test_cpu_asl.c` — 30 new checks across 11 new tests:
  returns OK/`pc += 2`; `count == 0` leaves the destination completely
  unchanged with `X` proven untouched via a poisoned-beforehand check;
  `count == 32` collapses the result with `C`/`X` from bit 0 of the
  original value; `count == 32` with bit 0 clear shows `V` still set
  (depends on "nonzero", not bit 0); `count > 32` shows `C`/`X`
  unconditionally clear regardless of bit 0; the count register's own
  value is masked to its low 6 bits (`count register = 67 -> count =
  3`); `ASL.L D3,D3` (same register for count and destination) reads
  the count before overwriting; register-field isolation; system-byte
  isolation; a double non-collision regression (against the quick-form
  opcode and against ASR's own register-count opcode); determinism.
- `tests/machine/test_cpu_asr.c` — 30 new checks across 11 new tests:
  mirrors ASL's own battery, substituting ASR's own sign-only
  `count >= 32` behavior (identical result/flags at `count == 32` and
  at a larger count with a differing bit 0, proving the genuine
  divergence from ASL's own count-sensitive shape).

60 new checks total across 22 new tests. NULL/uninitialized-argument
handling not duplicated - already fully covered by
`test_cpu_instruction_cycle.c`.

## Result-value formulas independently verified before any test was written

Since the register-count form's own `count == 0` and `count >= 32`
branches have no precedent in the quick-count family's own code, the
closed-form formulas were verified via a standalone 1152-case numeric
cross-check against an independently-coded bit-by-bit reference
implementation (see `asl_asr_register_semantics.md`) before
`test_cpu_asl.c`/`test_cpu_asr.c` were extended - zero mismatches
across all 64 possible count values, 9 operand patterns, and both
directions.

## Address planning

No Memory access exists in either handler, so there is no
opcode/data address-collision risk this Release - every new test
address was chosen from a fresh sequential range (`0x0C0-0x170`)
continuing directly from the quick-count form's own existing test
addresses (`0x000-0x0B0`), for consistency with every prior Release's
own discipline.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for this Release's own two new
opcode values BEFORE writing any code.

## Regression validation

Every pre-R0249 test file OTHER than `test_cpu_asl.c`/`test_cpu_asr.c`
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0249 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_asl`/`test_cpu_asr` are extended in place, not forked — only
the `verify` target's own descriptive echo strings were updated to
mention both quick-count and register-count forms.
