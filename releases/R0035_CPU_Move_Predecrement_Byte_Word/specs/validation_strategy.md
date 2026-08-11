# Technical Specification — Validation Strategy
Release: R0035_CPU_Move_Predecrement_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 72 new checks,
654 total in this suite), 18 tests per size (36 total):

- basic fetch-and-decrement correctness at each size, using a NON-A7
  register to establish the baseline (unexceptional) decrement amount
  explicitly, and a poison value at the original address confirming
  decrement-before-access
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- destination's stale upper bits proven preserved at each size
  (two-sided partial-width write)
- full register isolation (`poison_registers`), confirming the source
  address register's own post-decrement value at each size
- **the A7 byte-size exception, given dedicated weight**: both user-
  mode and supervisor-mode byte-size predecrement of A7 assert the
  exact `-2` decrement, directly contrasted against a non-A7
  register's own `-1` in a sibling test within the same suite; word-
  size A7 predecrement is confirmed to be the SAME `-2` any other
  register gets at that width
- a failed Memory read exercising the overflow-aware bounds-check
  branch (mirroring R0033's own failure test shape), confirmed via
  full `memcmp` to leave `cpu` completely unmodified, at each size
- misdecode regression at each size against THREE shapes: a still-
  unimplemented shape (source mode `001`), and dual non-collision
  proofs against BOTH R0027's own already-real `MOVE.B/W (An),Dn` AND
  R0031's own already-real `MOVE.B/W (An)+,Dn`
- determinism, and a dedicated "walks BACKWARD through memory" test at
  each size

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff.

Total checks freshly enumerated by direct per-suite execution: 2500
across all twenty suites (654 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0035 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0035 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 33rd consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_read8`/`read16`
unchanged, no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan, `predecrement_byte_amount`'s
own two-branch logic (`reg == 7` → 2, else → 1) was hand-traced during
Gate 4 against every register value 0-7, mirroring R0031's own
exhaustive trace for `postincrement_byte_amount`. Additionally, the
Release's own source was diffed against `postincrement_byte_amount`'s
own body to confirm `predecrement_byte_amount` is a textually
independent function (not a `#define`, not a thin wrapper calling
through to the postincrement helper) - a direct, mechanical check that
the naming-clarity precedent was actually honored in the implementation,
not just stated in the comments.
