# Technical Specification — Validation Strategy
Release: R0280_CPU_Exception_Trap

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_trap.c` — new file, 21 tests

- **Range boundaries (2 tests)**: `TRAP #0` maps to vector 32,
  `TRAP #15` maps to vector 47.
- **Return-address semantics (1 test)**: the pushed pc is TRAP's own
  address plus 2, not TRAP's own address — the defining difference
  from ILLEGAL.
- **CCR/IPL preservation (1 test)**: reused directly from R0279's own
  pattern.
- **Failure paths (2 tests)**: a vector-read failure (uninitialized
  memory) and a push failure (underflowing `ssp`) — the latter
  specifically confirming the temporary `pc+2` advance is rolled back
  on failure, the one new failure-handling shape this Release
  introduces beyond R0279's own.
- **Non-collision (1 test, 2 checks)**: RTE (`0x4E73`, just outside
  the `0xFFF0`-masked TRAP range) and ILLEGAL (`0x4AFC`, a different
  top nibble) both still decode through their own handlers.
- **Determinism (1 test)**.
- **Round trip (1 test)**: `TRAP #0` then `RTE` returns to exactly
  `original_pc + 2`, distinguishing TRAP's own normal-completion
  semantics from ILLEGAL's own fault semantics at the round-trip
  level (R0279's own round-trip test returns to `original_pc`
  exactly, by contrast).

21 tests total (some grouped as multiple `CHECK`s per named test
function, matching this codebase's own established convention).

### Canary-opcode correction: two pre-existing files, planned not reactive

A proactive grep for `0x4E4` across the header/source/test tree,
performed BEFORE any handler code was written, surfaced exactly two
existing references to `TRAP #0` (`0x4E40`) used as a "legally-
defined-but-undecoded" canary: `test_cpu_instruction_cycle.c` (R0004)
and `test_cpu_exception.c` (R0279). A second grep for `0x4800`
confirmed zero existing references, clearing `NBCD Dn` as the
replacement. Both files were corrected in this same Release, and both
suites re-verified passing after the correction - this was
anticipated during Gate 0, not discovered by a failing test run
afterward.

### No other pre-existing tests required updating

`grep`'d the entire test tree for the full `0x4E40`-`0x4E4F` range
before writing any test code: the only hits were the two sites above.

## Address planning

New TRAP tests reuse the `0x100`-range for opcode placement and
`0x300`/`0x2FA` for the stack-frame region (the same convention
`test_cpu_exception.c` already established), with vector-table
entries at `32*4=128` through `47*4=188` and handler targets at
`0x200`/`0x210` — chosen to stay well clear of both the opcode region
and Memory's own 1024-byte upper bound.

## Regression validation

Every pre-R0280 test file OTHER than `test_cpu_instruction_cycle.c`
and `test_cpu_exception.c` requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0280 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds; `handle_trap` is an internal decode
extension calling an already-isolated primitive, not a new integration
point. This Release's Gate 4 evidence includes an explicit `git diff`
check on both files, plus `am_status.h`, `am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target

`test_cpu_trap` is a new executable — added to `add_executable`/
`target_link_libraries`, `add_test`, and the `verify` target's own
`COMMAND`/`DEPENDS`/`COMMENT` lists.
