# Technical Specification — Validation Strategy
Release: R0081_CPU_Add_PC_Relative_Displacement

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` (extended in place, 20 new tests, 36
new checks, 1857 total checks in this suite), covering:

- a self-overlap test proving the base is EXACTLY `pc+2` (a single
  32-bit write at the extension word's own address simultaneously
  serves as both the displacement source and, with a zero
  displacement, the target value itself — proving the base is neither
  the opcode's own address nor the address after the extension word)
- basic sum, negative (sign-extended) displacement
- full isolation, including confirming every A register, including A7
  (usp/ssp), is completely untouched
- N/Z boundaries, a full four-quadrant V/C boundary matrix, X mirrors C
- system byte unaffected
- TWO distinct failure-point tests: the extension-word read failing,
  and the effective-address read failing after the extension word
  already succeeded
- an eight-sibling misdecode regression against R0059's own
  plain-indirect row, R0069's own Displacement row, R0075's own
  Absolute Short row, R0078's own Absolute Long row, `ADD.L Dn,Dn`
  (R0010), and ADDA.L's own opmode-111 shape
- determinism

## Regression validation

All other prior test files require **zero source edits**. `test_cpu_move.c`
remains unmodified (the TWENTY-THIRD consecutive Release to leave it
untouched).

Total checks freshly enumerated by direct per-suite execution: 5783
across all twenty suites (1857 in `test_cpu_add`, 3926 across the
other nineteen, all unchanged from their own pre-R0081 state).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0081 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h`/`am_status.h`/`am_memory.*` — re-
verified zero diff

ADR-0006 (R0004) still holds. `am_memory.h`/`.c` are untouched — this
Release reuses `am_memory_read16`/`read32` unchanged.

## The property requiring hand-verification beyond automated testing

That the PC-relative base is exactly `cpu->pc + 2` (not `cpu->pc` or
`cpu->pc + 4`) was already verified against Musashi's own
`m68ki_get_ea_pcdi` C implementation at MOVE's own R0053 — reused
directly here rather than re-derived, since this is a property of
PC-relative addressing in general, confirmed structurally by the
handler's own self-overlap test.

## One test-authoring bug this time

`test_add_l_pcdi_dn_adds_negative_displacement` initially wrote its
own opcode word at address `0x10` while setting `cpu.pc =
0x00000210` — a mismatch, since the CPU always executes from
`cpu.pc`. Fixed by placing the opcode word (and its own extension
word) at `0x210`/`0x212`, matching `cpu.pc`. Full detail in the
Release Document's own Section 9 and `../docs/README.md`.
