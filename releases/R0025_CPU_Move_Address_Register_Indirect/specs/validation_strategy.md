# Technical Specification — Validation Strategy
Release: R0025_CPU_Move_Address_Register_Indirect

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (extended in place, 29 new checks,
125 total in this suite):

- basic fetch-and-store correctness; the address register itself
  proven unchanged
- N/Z boundaries; V/C unconditionally cleared; X unaffected both
  states; system byte unaffected
- full register isolation (`poison_registers`, with the source
  address register overridden to a valid address so the read
  succeeds)
- A7 aliasing, verified in BOTH user mode (`usp`) and supervisor mode
  (`ssp`) - the highest-priority new fact this Release introduces
- a failed Memory read (out-of-range address), confirmed via full
  `memcmp` to leave `cpu` completely unmodified
- misdecode regression: a source-mode-`001` (Address Register Direct)
  opcode is rejected, not misdecoded as this Release's own
  mode-`010` indirect fetch
- determinism, and reproducibility across four instructions reading
  from the same address into different destination registers

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

All eighteen other prior test files require **zero source edits** -
verified via `git diff --stat` showing no changes. Only
`test_cpu_move.c` (planned extension, same mnemonic) shows a diff.

Total: 1267 checks passing across all twenty suites (1238 pre-existing
+ 29 new).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0025 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 23rd consecutive Release.

## The property requiring hand-verification beyond automated testing

Per this Release's own Verification plan, `read_address_register`'s
own `reg == 7` branch was hand-traced during Gate 4 against
`am_cpu_get_a7`'s own signature and behavior, confirming the helper
never indexes `cpu->a[7]` (an out-of-bounds access) under any input -
the same "don't just trust that it compiles and passes" discipline
every prior boundary-sensitive Release has applied, here applied to
an array-bounds property rather than a numeric one. A compiler is not
guaranteed to catch an out-of-bounds read into adjacent struct fields
(the access would very plausibly "work" by accident, reading
`cpu->usp`'s own memory location due to struct layout, masking the
bug entirely) - manual verification of the guard itself, not just the
test suite's own passing result, was treated as necessary.
