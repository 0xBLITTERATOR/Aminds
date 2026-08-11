# Technical Specification — Validation Strategy
Release: R0029_CPU_Move_Postincrement

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 33 new checks,
327 total in this suite), 16 tests:

- basic fetch correctness, with a single sharp test proving BOTH the
  pre-increment fetch address AND the post-read increment amount via
  distinct poison values at each address
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register isolation (`poison_registers`, with the source address
  register overridden to a valid address so the read succeeds), the
  address register's own post-increment value explicitly checked
- A7 aliasing on BOTH the read and the write-back side, verified in
  BOTH user mode (`usp`) and supervisor mode (`ssp`)
- a failed Memory read (out-of-range address), confirmed via full
  `memcmp` to leave `cpu` completely unmodified INCLUDING the address
  register (not incremented on failure)
- misdecode regression, two kinds: a still-unimplemented shape
  (source mode `001`, reusing R0025's own `OPCODE_MOVE_L_AN_DIRECT_
  SHAPE`) and, new in kind, a proof that R0025's own already-REAL
  sibling opcode (mode `010`) continues to decode correctly and is
  unaffected by this Release's own new row
- determinism, and a dedicated "walks through memory" test executing
  four instructions against the SAME address register, confirming the
  quintessential postincrement use case (sequential array traversal)
  end to end

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff.

Total checks freshly enumerated by direct per-suite execution: 2173
across all twenty suites (327 in `test_cpu_move`, 1846 across the
other nineteen, all unchanged from their own pre-R0029 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0029 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds, 27th consecutive Release. `am_memory.h`/
`.c` are untouched - this Release reuses `am_memory_read32` unchanged,
no new Memory primitive needed.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan, `write_address_register`'s
own `reg == 7` branch was hand-traced during Gate 4 against
`am_cpu_set_a7`'s own signature and behavior, confirming the helper
never indexes `cpu->a[7]` (an out-of-bounds access) under any input -
the same discipline R0025's own `read_address_register` verification
applied, here applied to the write-back direction. The read-then-
increment ORDERING was additionally hand-traced against
`handle_move_l_pi_dn`'s own source code line by line, confirming
`write_address_register` is called only after `am_memory_read32`
returns `AM_OK`, and using the `address` local computed BEFORE the
call - not `cpu->a[reg]`'s own (potentially already-mutated) value.
