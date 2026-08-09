# Technical Specification — Validation Strategy
Release: R0004_CPU_Instruction_Cycle

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_instruction_cycle.c` — same dependency-free
`[PASS]`/`[FAIL]` style as `test_cpu_reset.c`, verifying:

- NOP executes and returns `AM_OK`;
- `pc` advances by exactly 2 (not 1, not 4);
- D0-D7, A0-A6, USP, SSP and SR are all unchanged by NOP
  (sentinel-poisoned beforehand);
- determinism across two independently initialized/executed
  instances with identical starting state;
- repeatability: N consecutive NOPs advance `pc` by exactly 2×N,
  reproducible across two identically-seeded instances;
- correct rejection of NULL `cpu`, NULL `memory`, uninitialized `cpu`,
  and uninitialized `memory`;
- an unimplemented-but-legally-defined opcode (RTS, 0x4E75 — chosen
  specifically to demonstrate this is *not* the hardware Illegal
  Instruction case) returns `AM_ERROR_OPCODE_NOT_IMPLEMENTED`, verified
  via a full pre/post `am_cpu_t` snapshot comparison (`memcmp`), not
  just a `pc`-only spot check;
- a two-step boundary test at the exact edge of the interim memory
  backing store: NOP at `AM_MEMORY_INTERIM_SIZE - 2` succeeds and
  advances `pc` to exactly `AM_MEMORY_INTERIM_SIZE`; a further fetch
  from that address is rejected, with `cpu` state (full snapshot)
  unchanged;
- `am_memory_read16`/`write16` round-trip correctly, with the stored
  byte order verified explicitly as big-endian, plus out-of-range
  rejection.

Run via `cmake --build build --target verify`, alongside R0001's,
R0002's and R0003's existing checks (extended, not replaced).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002) greps
`src/machine/` for `malloc`/`calloc`/`realloc`/`free`; it automatically
covers the new R0004 code with no modification needed.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## Regression against R0001, R0002 and R0003

R0001's `verify_repository.sh` and `amcheck`, R0002's
`test_machine_skeleton`, and R0003's `test_cpu_reset` are unchanged and
continue to pass. `src/machine/am_machine.c` and
`include/aminds/am_machine.h` — the coordinator ADR-0006 explicitly
promises not to touch — are verified via an empty `git diff`, not only
via the regression test passing, making ADR-0006's central claim
directly checkable.
