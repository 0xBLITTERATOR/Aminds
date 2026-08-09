# Technical Specification — Validation Strategy
Release: R0008_CPU_Register_To_Register_Move

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_move.c` (new, 29 checks) — same
dependency-free `[PASS]`/`[FAIL]` style as `test_cpu_ext.c`, verifying:

- basic effect and PC advance;
- **source register left unchanged** — this project's first test
  needing to verify two registers' post-state after one instruction;
- N/Z at their data-dependent boundaries; V/C unconditionally cleared;
  X unaffected both directions; system byte unaffected;
- **register-field-extraction correctness at both endpoints**
  (`dst=7,src=0` and `dst=0,src=7`) — proves the two 3-bit fields
  aren't shifted or masked incorrectly, the single highest-risk new
  defect this Release introduces;
- **full two-register isolation**: poisoned registers, a specific
  `dst,src` pair, verifying the destination receives the source's
  value, the source itself is unchanged, and every *other* register
  (D, A, usp, ssp) is unaffected;
- **`MOVE.L D3,D3` same-register legal no-op**: value unchanged, flags
  still correctly computed, pc still advances — a real, legal,
  degenerate encoding nothing in the mask forbids;
- **MOVEA-adjacency misdecode regression**: a destination-mode-`001`
  opcode is rejected via `AM_ERROR_OPCODE_NOT_IMPLEMENTED`, with a
  full pre/post `am_cpu_t` comparison proving non-partial-update;
- determinism across independently executed instances;
- repeatability across an N-instruction sequence.

NULL/uninitialized-argument handling is not duplicated — already
fully covered, opcode-independent, by `test_cpu_instruction_cycle.c`.

## Regression validation

All six prior test files (`test_cpu_instruction_cycle.c`,
`test_cpu_moveq.c`, `test_cpu_clr.c`, `test_cpu_not.c`,
`test_cpu_swap.c`, `test_cpu_ext.c`) require **zero source edits**;
all six suites' existing checks continue to pass unmodified —
verified both by the suites passing and by `git diff --stat` showing
no changes. **Full regression discipline is restored this Release**:
MOVE.L Dn,Dn's opcode space (top nibble `0x2`) does not overlap any
existing instruction's space (`0x4` for CLR/NOT/SWAP/EXT, `0x7` for
MOVEQ), so no adjacency conflict is expected — unlike R0007, which had
to intentionally update `test_cpu_swap.c` because EXT's own opcodes
became real.

`test_machine_skeleton` and `test_cpu_reset` also continue to pass
unmodified.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0008 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 6th consecutive Release. This Release's
Gate 4 evidence includes an explicit `git diff` check on both files.
