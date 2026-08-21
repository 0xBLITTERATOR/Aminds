# Technical Specification — Validation Strategy
Release: R0268_CPU_Immediate_Ccr

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### Three existing files extended in place, 7 new tests each (21 total)

`tests/machine/test_cpu_ori.c`, `test_cpu_andi.c`, `test_cpu_eori.c`
each gain a new, clearly-separated "`#imm,CCR`" section:

- **basic**: confirms `AM_OK`, `pc+4`, and the correct bitwise-combined
  CCR value for a representative operand pair.
- **result_becomes_ccr_directly**: the critical differentiator test —
  an operand pair where the correct "whole byte replaced" formula and
  a wrong "clear V/C afterward" formula (mistakenly carried over from
  the Dn-only forms) produce different results, proving which one this
  codebase actually implements.
- **leaves_system_byte_unaffected**: Trace/Supervisor/IPL bits
  unchanged, using an immediate of `0xFF` in the low byte (maximal
  possible CCR disturbance) to make the claim as strong as possible.
- **immediate_read_failure_leaves_cpu_completely_unchanged**: the
  standard fallible-read convention every immediate-fetching handler
  in this codebase already follows.
- **does_not_misdecode_dn_shape**: confirms the mnemonic's own
  already-existing Dn-only form (R0266) still decodes correctly,
  unaffected by this Release's own new fixed-CCR row.
- **does_not_misdecode_&lt;adjacent-mnemonic&gt;_ccr_shaped_opcode**: ORI
  checks against ANDI's own CCR opcode; ANDI checks against ORI's;
  EORI checks against ADDI's own Dn-only opcode (the nearest
  immediate-group neighbor across the Bit Manipulation family's own
  gap, mirroring R0266's own equivalent EORI check).
- **is_deterministic_across_instances**: standard comparison.

### No pre-existing tests required updating

`grep`'d the entire test tree for all three new MATCH values before
writing any test code: zero collisions with any existing literal
opcode construction.

## Address planning

Each file's own new CCR section uses the `0x100`-`0x150` opcode-PC
range, independent per file (each test file is its own separate
executable with its own fresh `am_cpu_t`/`am_memory_t`).

## Regression validation

Every pre-R0268 test file OTHER than `test_cpu_ori.c`/`test_cpu_
andi.c`/`test_cpu_eori.c` requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0268 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_ori`/`test_cpu_andi`/`test_cpu_eori` are extended in place,
not forked — only the `verify` target's own descriptive `COMMENT`/
echo strings were updated to mention the new CCR-form coverage.
