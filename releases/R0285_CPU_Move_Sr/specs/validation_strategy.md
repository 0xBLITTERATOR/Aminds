# Technical Specification — Validation Strategy
Release: R0285_CPU_Move_Sr

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_move_sr.c` — new file, 40 checks

Following the CLR/NOT/ASL/ASR/MOVEA/MOVE-CCR-established convention
of a full battery on the richest form (AI) with lighter representative
coverage elsewhere:

- **AI (full battery, 7 tests)**: basic correctness, the full-16-bit-
  sr differentiator (Trace genuinely set, distinguishing from MOVE
  <ea>,CCR), self-demotion out of Supervisor mode, a fallible source
  read leaves `cpu` completely unchanged, adjacency against the
  CCR-shaped sibling (differs by exactly bit 9), Privilege Violation
  raised correctly with full frame verification and confirmation the
  source `<ea>` is never read, determinism.
- **Dn/An/PI/PD/DI/IX/AW/AL/PCDI/PCIX/IMM (11 tests)**: one basic-
  correctness test each, confirming the correct effective address (or
  register read) and PC advancement per form, each with Supervisor
  pre-set so the test exercises the instruction's own effect rather
  than the violation path.

18 named test functions, 40 individual `CHECK` assertions total.

### No pre-existing tests required updating

`grep`'d the entire header/source/test tree for all twelve new MATCH
values before writing any test code: zero collisions.

## Address planning

New Move SR tests reuse the `0x100`-range for opcode placement and
`0x300`/vector-8-at-`32`/handler-target-`0x400` for the Privilege
Violation test, the same convention `test_cpu_move_ccr.c` and every
prior privilege-related test file already established.

## Regression validation

Every pre-R0285 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0285 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds; this Release adds no new integration
point. Gate 4 evidence includes an explicit `git diff` check on both
files, plus `am_status.h`, `am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target, no repeat of R0284's own bug

`test_cpu_move_sr` is a new executable — added to `add_executable`/
`target_link_libraries`, `add_test`, and the `verify` target's own
`COMMAND`/`DEPENDS`/`COMMENT` lists. R0284's own lesson (a literal
`<ea>` inside a `COMMAND ... echo` string breaks the shell) was
applied proactively: this Release's own new echo string uses plain
"ea", confirmed clean on the first build.
