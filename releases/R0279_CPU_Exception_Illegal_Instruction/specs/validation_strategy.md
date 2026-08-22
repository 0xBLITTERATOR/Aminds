# Technical Specification — Validation Strategy
Release: R0279_CPU_Exception_Illegal_Instruction

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_exception.c` — new file, 18 tests

Organized in four sections, mirroring `test_cpu_bsr_rts.c`'s own
precedent of bundling a push mechanism and its matching pop mechanism
in one file:

- **`am_cpu_raise_exception` direct (8 tests)**: basic
  vector-read-plus-push-plus-state-set correctness; the real PC-then-
  SR push order and exact frame offsets; Supervisor set and Trace
  cleared on entry; the interrupt priority mask and every CCR bit
  (X/N/Z/V/C) left unchanged; `ssp` targeted explicitly even when
  called from simulated user mode (Supervisor clear, `usp` distinct
  from `ssp`, beforehand); a vector-read failure (via an
  uninitialized `am_memory_t`, since every `vector_number*4` for a
  `uint8_t` vector tops out at 1020 — always within Memory's own
  1024-byte range, so out-of-range addressing alone cannot trigger
  this path) leaves `cpu` completely unchanged; a PC-push failure (via
  an `ssp` value that underflows the frame-size subtraction) leaves
  BOTH `cpu` and `memory` completely unchanged; determinism across two
  independently executed instances with identical starting state.
- **`ILLEGAL` opcode end-to-end (4 tests)**: raises vector 4 and sets
  Supervisor; pushes the address of the ILLEGAL opcode itself (pc
  never advanced past it); a regression test confirms TRAP #0
  (`0x4E40`, a legally-defined-but-undecoded opcode, NOT the reserved
  ILLEGAL encoding) still returns `AM_ERROR_OPCODE_NOT_IMPLEMENTED`
  unchanged; determinism.
- **`RTE` opcode (5 tests)**: basic pop-and-restore correctness; an SR
  pop failure and a PC pop failure (the latter with the SR pop
  deliberately made to succeed first) each leave `cpu` completely
  unchanged — the PC-pop-failure case specifically confirms `sr` is
  NOT partially applied; full isolation (every D/A register and `usp`
  unaffected); determinism.
- **Round trip (1 test)**: executes `ILLEGAL` then `RTE` in sequence
  and confirms complete restoration of `pc`, `sr` (Supervisor/Trace
  included), and `ssp` — mirroring BSR+RTS's own established
  round-trip test precedent.

18 tests total.

### One authoring-time bug caught by the first test run

An initial draft used `0x00000400` (exactly Memory's own 1024-byte
bound) as a fetch address for RTE's own opcode in several tests — a
valid bare `pc` value, but out-of-range for an actual opcode fetch
(`am_memory_read16` requires `address + 2 <= 1024`, i.e.
`address <= 1022`). The first `./build/test_cpu_exception` run failed
8 of these checks with `AM_ERROR_INVALID_ARGUMENT`; root-caused via a
standalone debug harness isolating `am_memory_read16` directly, then
corrected to `0x00000200` throughout the file. Re-run confirmed all
18 tests pass. No production code was implicated — the bug was
confined entirely to test data.

### No pre-existing tests required updating

`grep`'d the entire test tree for the two new opcode literals
(`0x4AFC`, `0x4E73`) before writing any test code: zero collisions
with any existing literal opcode construction.

## Address planning

New exception tests reuse the established `0x100`-range for opcode
placement and `0x300`/`0x2FA` for the stack-frame region (the same
convention `test_cpu_bsr_rts.c` and the Shift/Rotate memory-form test
files already use), with `0x200` chosen as the vector-4 handler
target address specifically to stay well clear of Memory's own
1024-byte upper bound while remaining distinct from both the opcode
region and the frame region.

## Regression validation

Every pre-R0279 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0279 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds; `am_cpu_raise_exception` is a new
CPU-subsystem primitive, not wired into `am_machine_step`. This
Release's Gate 4 evidence includes an explicit `git diff` check on
both files, plus `am_status.h`, `am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target

`test_cpu_exception` is a new executable (unlike every R0269-R0278
Release, which extended existing test files) — added to
`add_executable`/`target_link_libraries`, `add_test`, and the
`verify` target's own `COMMAND`/`DEPENDS`/`COMMENT` lists.
