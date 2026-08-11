# Technical Specification — Validation Strategy
Release: R0031_CPU_Move_Postincrement_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 68 new checks,
433 total in this suite), 17 tests per size (34 total):

- basic fetch-and-increment correctness at each size, using a NON-A7
  register to establish the baseline (unexceptional) increment amount
  explicitly
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- destination's stale upper bits proven preserved at each size
  (two-sided partial-width write)
- full register isolation (`poison_registers`), confirming the source
  address register's own post-increment value at each size
- **the A7 byte-size exception, given dedicated weight**: both user-
  mode and supervisor-mode byte-size postincrement of A7 assert the
  exact `+2` increment, directly contrasted against a non-A7
  register's own `+1` in a sibling test within the same suite; word-
  size A7 postincrement is confirmed to be the SAME `+2` any other
  register gets at that width, proving the exception does NOT apply
  there rather than leaving it untested
- a failed Memory read (out-of-range address), confirmed via full
  `memcmp` to leave `cpu` completely unmodified, at each size
- misdecode regression at each size: a still-unimplemented shape
  (source mode `001`) and a proof that R0027's own already-real
  sibling opcode (mode `010`) continues to decode correctly
- determinism, and a dedicated "walks through memory" test at each
  size confirming the quintessential postincrement use case

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff.

Total checks freshly enumerated by direct per-suite execution: 2279
across all twenty suites (433 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0031 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0031 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 29th consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_read8`/`read16`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan,
`postincrement_byte_amount`'s own two-branch logic (`reg == 7` → 2,
else → 1) was hand-traced during Gate 4 against every register value
0-7, confirming exactly one register (7) takes the exceptional path -
not merely trusting the two test cases (A3 and A7) to imply correctness
for the other six untested registers, since the function's own logic
is a simple enough two-branch conditional that a full manual trace
across all eight inputs is cheap and removes any doubt.
