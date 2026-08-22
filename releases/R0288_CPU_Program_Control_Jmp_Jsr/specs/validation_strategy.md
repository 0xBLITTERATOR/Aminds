# Technical Specification — Validation Strategy
Release: R0288_CPU_Program_Control_Jmp_Jsr

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_jmp_jsr.c` — new file, 51 checks

Following the CLR/NOT/ASL/ASR/LEA/PEA-established convention of a
full battery on the richest form (AI) with lighter representative
coverage elsewhere:

- **JMP AI (full battery, 3 tests)**: basic correctness (pc set
  directly, a replacement not an addition), sr/registers unaffected,
  determinism.
- **JMP remaining forms (7 tests)**: one basic-correctness test each
  (DI, IX, AW, AL, PCDI, PCIX), plus a dedicated extension-word-read-
  failure test on DI (the form with the smallest nonzero extension-
  word footprint).
- **JSR AI (full battery, 6 tests)**: basic correctness, the correct
  return-address arithmetic, `usp`-in-User-mode vs `ssp`-in-
  Supervisor-mode confirmed via `am_cpu_get_a7`/`set_a7`'s own
  current-mode-dependent behavior, a fallible push leaves `cpu`
  completely unchanged, sr/other-registers unaffected, determinism.
- **JSR remaining forms (6 tests)**: one basic-correctness test each
  (DI, IX, AW, AL, PCDI, PCIX), each also confirming the correct
  per-form return-address arithmetic.
- **Round trip (1 test)**: JSR then RTS confirms the pair are exact
  inverses.

23 named test functions, 51 individual `CHECK` assertions total.

### Two authoring-time test-data bugs caught and fixed

The first run of this file failed 21 checks across 7 test functions,
traced to two root causes in the test's own data (not in `am_cpu.c`/
`am_cpu.h`): an out-of-range `ssp` value (`0x500`, exceeding Memory's
own 1024-byte range) used in six JSR basic-correctness tests, and the
round-trip test's own subroutine target address (`0x400`, exactly at
Memory's own 1024-byte boundary) being genuinely dereferenced by the
round-trip's own second instruction fetch. Both corrected (ssp moved
to `0x300`, subroutine target moved to `0x200`), re-run confirmed all
51 checks pass.

### No pre-existing tests required updating

`grep`'d the entire header/source/test tree for the full
`0x4E80`-`0x4EFF` range before writing any code: zero collisions.

## Address planning

New JMP/JSR tests use the `0x100`-range for opcode placement,
`0x300`-`0x400` for JMP/JSR jump targets (never dereferenced except
in the round-trip test, which uses `0x200` specifically to stay
safely in-bounds), and `0x300`/`0x2FC` for the JSR stack-frame
region — the same convention `test_cpu_bsr_rts.c` already established.

## Regression validation

Every pre-R0288 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0288 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds; this Release adds no new integration
point. Gate 4 evidence includes an explicit `git diff` check on both
files, plus `am_status.h`, `am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target

`test_cpu_jmp_jsr` is a new executable — added to `add_executable`/
`target_link_libraries`, `add_test`, and the `verify` target's own
`COMMAND`/`DEPENDS`/`COMMENT` lists.
