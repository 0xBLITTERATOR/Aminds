# Technical Specification — Validation Strategy
Release: R0003_CPU_Reset_Sequence

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_reset.c` — same dependency-free
`[PASS]`/`[FAIL]` style as R0002's `test_machine_skeleton.c`,
verifying:

- RESET correctly reads SSP from address 0 and PC from address 4 of a
  seeded memory image;
- RESET sets `SR` to exactly `0x2700` (S=1, T=0, IPL=7);
- RESET does not modify D0-D7, A0-A6, or USP;
- RESET is idempotent given unchanged memory content;
- RESET correctly rejects a NULL `cpu`, a NULL `memory`, an
  uninitialized `cpu`, and an uninitialized `memory`;
- `am_memory_read32`/`write32` round-trip correctly, with the stored
  byte order verified explicitly as big-endian (not just round-trip
  equality — see `interim_memory_model.md`);
- an out-of-range memory address is rejected by both accessors;
- `am_machine_reset`'s cascade correctly threads `machine->memory`
  into `am_cpu_reset`, producing the expected `cpu` state through the
  public `am_machine_init`/`am_machine_reset` lifecycle alone;
- RESET is deterministic across two independently initialized/reset
  CPU+Memory instances with identical memory content;
- `am_cpu_dump_state` produces correctly formatted output for a known
  state and rejects an undersized buffer instead of truncating.

Run via `cmake --build build --target verify`, alongside R0001's and
R0002's existing checks (extended, not replaced).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged from R0002) greps
`src/machine/` for `malloc`/`calloc`/`realloc`/`free`; it automatically
covers the new R0003 code with no modification needed.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## Regression against R0001 and R0002

R0001's `verify_repository.sh` and `amcheck`, and R0002's
`test_machine_skeleton`, are unchanged and continue to pass — this
Release rewrites `am_cpu.*`/`am_memory.*` (documented in R0002 as
placeholders meant to be filled in) and makes a one-line change to
`am_machine.c`'s `am_cpu_reset` call site; it does not alter any other
R0001/R0002 deliverable or behavior.
