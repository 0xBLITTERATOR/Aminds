# Technical Specification — Validation Strategy
Release: R0289_CPU_Program_Control_Link_Unlk

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_link_unlk.c` — new file, 26 checks

- **LINK (5 tests)**: basic correctness for a non-A7 register (push,
  frame-pointer establishment, displacement reservation, all
  hand-verified); the `An == A7` special case (pushed value = old A7,
  final A7 reflects both mutations sequentially); a displacement-
  read-failure test; a push-failure test; determinism.
- **UNLK (4 tests)**: basic correctness for a non-A7 register; the
  `An == A7` special case (final A7 = restored value + 4, not the
  restored value alone); a pop-failure test confirming the pop is
  attempted before any mutation; determinism.
- **Round trip (1 test)**: LINK then UNLK for a non-A7 register
  confirms the pair are exact inverses.

10 named test functions, 26 individual `CHECK` assertions total. The
file's own trailing comment explicitly documents (without asserting
as a test) that `LINK A7` then `UNLK A7` does NOT round-trip, per the
finding in `specs/link_unlk_semantics.md`.

### Two implementation bugs caught before this file was even written

Both LINK's own missing unconditional A7 commit and UNLK's own
overwrite-instead-of-build-on-top-of ordering (see `specs/accuracy_
classification.md` for the full account) were caught via direct
hand-tracing and a standalone debug harness during implementation,
before this test file existed. All 26 checks passed on the first run
of the finished test file.

### No pre-existing tests required updating

`grep`'d the entire header/source/test tree for the full
`0x4E50`-`0x4E5F` range before writing any code: zero collisions.

## Address planning

New LINK/UNLK tests use the `0x100`-range for opcode placement and
`0x2FC`/`0x300` for the stack-frame region — the same convention
`test_cpu_bsr_rts.c` and `test_cpu_jmp_jsr.c` already established.

## Regression validation

Every pre-R0289 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0289 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds; this Release adds no new integration
point. Gate 4 evidence includes an explicit `git diff` check on both
files, plus `am_status.h`, `am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target

`test_cpu_link_unlk` is a new executable — added to `add_executable`/
`target_link_libraries`, `add_test`, and the `verify` target's own
`COMMAND`/`DEPENDS`/`COMMENT` lists.
