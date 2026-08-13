# Technical Specification — Validation Strategy
Release: R0061_CPU_Add_Address_Register_Indirect_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 40 new tests, 84
new checks, 317 total checks in this suite), 20 tests x 2 sizes,
covering:

- basic sum, destination's own stale upper bits preserved
- address register left unchanged
- full isolation (`poison_registers`)
- N/Z boundaries, a full four-quadrant V/C boundary matrix per size,
  X mirrors C
- system byte unaffected
- A7-as-base in both user and supervisor mode
- ONE failure-point test per size (the source read failing)
- misdecode regression against ADD.L (An),Dn, ADD.B/W Dn,Dn, and
  ADDA.W's own opmode-011 shape
- determinism, and a repeated-N-times test confirming `pc` advances by
  `2*N`, with D0 (starting at 0) accumulating the SAME unchanging
  Memory-sourced value four times (this is the read direction — Memory
  is never written back)

## Regression validation

All other prior test files require **zero source edits** — verified
via `git status --short` showing no changes outside `test_cpu_add.c`,
`am_cpu.h`, `am_cpu.c`, and `CMakeLists.txt`. `test_cpu_move.c` remains
unmodified (the third consecutive Release to leave it untouched).

Total checks freshly enumerated by direct per-suite execution: 4243
across all twenty suites (317 in `test_cpu_add`, 3926 across the other
nineteen, all unchanged from their own pre-R0061 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0061 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 56th consecutive Release. `am_memory.h`/
`.c` are untouched — this Release reuses `am_memory_read8`/`read16`
unchanged, both already existing since R0027.

## The property requiring hand-verification beyond automated testing

Re-confirmed, rather than assumed, that ADD's own byte-sized read wave
introduces no new machinery — checked the actual facts (am_memory_read8
already exists; no A7 exception at Address Register Indirect for any
mnemonic) and confirmed via Musashi's own C decode logic that the read
is a genuine narrow read, not masked from a wider one.

## One test-authoring bug caught and fixed during Gate 4 (not a
production bug)

Both `repeated_n_times_is_reproducible` tests (byte and word) initially
asserted the wrong final accumulator value ("doubling each time,
1,2,4,8,16" = 16), copied mistakenly from a different mental model.
Since this Release is the READ direction, Memory is never written
back — the same unchanging value (1) is read and added four times to
D0 (starting at 0), giving 4, not 16. Caught on first test run (2
checks failed) and fixed by correcting both assertions and their own
explanatory messages.
