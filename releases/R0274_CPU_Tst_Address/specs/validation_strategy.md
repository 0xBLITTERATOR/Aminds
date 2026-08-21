# Technical Specification — Validation Strategy
Release: R0274_CPU_Tst_Address

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_tst.c` — extended in place, 20 new tests

Following the CLR/NOT/CMPI-established convention of a full battery
on the richest form (AI, at `.L`) with lighter representative coverage
elsewhere, adapted for TST's own read-only, no-immediate shape:

- **AI at `.L` (full battery)**: basic correctness (N set for a
  negative value), Z set for exact zero, V/C unconditionally cleared
  (reused verbatim from the Dn-only forms), X left untouched, a single
  fallible destination read tested (confirming cpu state completely
  unchanged on failure — simpler than every immediate-group Release's
  own TWO-fallible-read tests, since TST has no immediate to fetch),
  full isolation via poisoning PLUS an explicit before/after memory
  comparison confirming the tested long word itself is genuinely
  unchanged (TST never writes back, even to its own destination),
  system byte unaffected, does-not-misdecode-the-Dn-form, determinism.
  9 tests.
- **PI/PD/DI/IX/AW/AL at `.L`**: one basic-correctness test each,
  each confirming the correct effective address, the correct address-
  register side effect where applicable (postincrement/predecrement),
  and the flags set from the value read. 6 tests.
- **AI at `.B`/`.W`**: one basic-correctness test and one
  does-not-misdecode-sibling-sizes test per size. 4 tests.

Additionally: re-ran (unmodified) the pre-existing R0260 regression
test confirming TST's own still-illegal An-direct mode (`0x4A08`,
mode `001`) continues to be rejected as
`AM_ERROR_OPCODE_NOT_IMPLEMENTED`, distinct from this Release's own
new AI form (`0x4A10`, mode `010`).

20 tests total.

### No pre-existing tests required updating

`grep`'d the entire test tree for all twenty-one new MATCH values
before writing any test code: zero collisions with any existing
literal opcode construction, including zero collision with the
pre-existing An-direct regression test's own opcode value.

## Address planning

New TST memory-form tests reuse the identical `0x100`-`0x240` opcode-
PC range, with destination memory at `0x300`-`0x314` and `0x2FC` for
the predecrement form — the same ranges every prior memory-form test
file has established, since each test file is an independent
executable with its own fresh `am_cpu_t`/`am_memory_t` per test.

## Regression validation

Every pre-R0274 test file OTHER than `test_cpu_tst.c` requires
**zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0274 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_tst` is extended in place, not forked — only the `verify`
target's own descriptive `COMMENT`/echo string was updated to mention
the new memory-form coverage.
