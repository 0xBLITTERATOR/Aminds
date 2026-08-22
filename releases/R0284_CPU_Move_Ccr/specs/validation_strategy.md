# Technical Specification — Validation Strategy
Release: R0284_CPU_Move_Ccr

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_move_ccr.c` — new file, 36 checks

Following the CLR/NOT/ASL/ASR/MOVEA-established convention of a full
battery on the richest form (AI) with lighter representative coverage
elsewhere:

- **AI (full battery, 7 tests)**: basic correctness, CCR REPLACED
  (not combined - a dedicated differentiator test with non-
  overlapping bit patterns), system byte unaffected, a fallible
  source read leaves `cpu` completely unchanged, full isolation (no
  register or extra memory touched beyond the source), does-not-
  misdecode-the-adjacent-Dn-shaped-form, determinism.
- **Dn/An/PI/PD/DI/IX/AW/AL/PCDI/PCIX/IMM (11 tests)**: one basic-
  correctness test each, confirming the correct effective address (or
  register read) and PC advancement per form.

36 checks total across 18 named test functions.

### No pre-existing tests required updating

`grep`'d the entire header/source/test tree for all twelve new MATCH
values before writing any test code: zero collisions with any
existing literal opcode construction.

## Address planning

New Move CCR tests reuse the `0x100`-range for opcode placement and
`0x300`/`0x2FE` for source memory (the AI/PD-adjacent range), the
same convention MOVEA's own test file already established.

## Regression validation

Every pre-R0284 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0284 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds; this Release adds no new integration
point. Gate 4 evidence includes an explicit `git diff` check on both
files, plus `am_status.h`, `am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target, one authoring bug caught and fixed

`test_cpu_move_ccr` is a new executable — added to `add_executable`/
`target_link_libraries`, `add_test`, and the `verify` target's own
`COMMAND`/`DEPENDS`/`COMMENT` lists. The first `verify` build failed
due to a literal `<ea>` inside a `COMMAND ... echo` string being
interpreted as shell input redirection; corrected to plain "ea" in
that one string, re-verified clean immediately after.
