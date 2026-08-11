# Technical Specification — Validation Strategy
Release: R0033_CPU_Move_Predecrement

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 35 new checks,
544 total in this suite), 17 tests:

- basic fetch correctness, with a single sharp test proving decrement-
  before-access via distinct poison values at the original and new
  (decremented) addresses
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register isolation (`poison_registers`, with the source address
  register overridden to a valid address so the read succeeds), the
  address register's own post-decrement value explicitly checked
- A7 aliasing on BOTH the read and write-back side, verified in BOTH
  user mode (`usp`) and supervisor mode (`ssp`)
- a failed Memory read exercising the OVERFLOW-aware branch of the
  bounds check (a wrapped, below-zero decremented address), confirmed
  via full `memcmp` to leave `cpu` completely unmodified INCLUDING the
  address register (not decremented on failure) - deliberately
  different from every prior addressing-mode Release's own too-high-
  address failure test
- misdecode regression against THREE distinct shapes: a still-
  unimplemented shape (source mode `001`), and non-collision proofs
  against BOTH R0025's own already-real `MOVE.L (An),Dn` (mode `010`)
  AND R0029's own already-real `MOVE.L (An)+,Dn` (mode `011`) - the
  first Release needing two sibling-row non-collision checks at once
- determinism, and a dedicated "walks BACKWARD through memory" test
  executing four instructions against the same address register,
  confirming the quintessential predecrement use case (e.g. popping a
  stack) end to end - the mirror image of R0029's own forward-walk
  test

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff.

Total checks freshly enumerated by direct per-suite execution: 2390
across all twenty suites (544 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0033 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0033 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 31st consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_read32` unchanged,
no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan, `handle_move_l_pd_dn`'s own
source was hand-traced line by line during Gate 4 to confirm
`am_memory_read32` is called with `new_address` (the already-
decremented local), never with `read_address_register`'s own raw
return value - the specific bug shape this Release's own risk analysis
identified as most plausible (see
`specs/accuracy_classification.md`). The overflow-wraparound failure
path was additionally hand-traced against `am_memory_read32`'s own
source (`address + 4u < address`) to confirm the specific address
value chosen (`0x00000002`, decrementing to `0xFFFFFFFE`) genuinely
exercises the overflow branch and not merely the ordinary too-high
branch.
