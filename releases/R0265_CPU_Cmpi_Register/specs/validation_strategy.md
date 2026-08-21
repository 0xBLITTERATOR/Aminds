# Technical Specification — Validation Strategy
Release: R0265_CPU_Cmpi_Register

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_cmp.c` — extended in place, 12 new tests, clearly separated from the pre-existing `_imm_dn_` section

Given that this file already contains a `_imm_dn_` test section
covering a DIFFERENT, already-implemented encoding (CMP's own general
opcode with an immediate-mode EA), the new CMPI section is placed in
its own clearly-labeled block with its own opcode-builder helpers
(`cmpi_b_opcode`/`cmpi_w_opcode`/`cmpi_l_opcode`, distinct from the
pre-existing `cmp_{b,w,l}_imm_opcode`), to avoid any reader confusing
the two:

- **`.L` (primary size)**: basic correctness (`AM_OK`, `pc+6`,
  Dn unchanged, N=Z=V=C=0 for a simple case), CMP's own already-
  established V-flag boundary reused verbatim, immediate-read-failure
  leaves cpu completely unchanged, full-register-file isolation via
  poisoning, X unaffected (CMPI does not mirror C into X, matching
  every CMP handler's own convention), system byte unaffected, the
  critical does-not-misdecode-general-cmp-imm-shape test (confirming
  CMPI's own new opcode and the pre-existing CMP-general-immediate-EA
  opcode never collide, using operand values that would be
  observably distinguishable were the routing wrong), determinism.
  8 tests.
- **`.B`/`.W`**: one basic-correctness test and one
  does-not-misdecode-sibling-sizes test per size, mirroring the
  compact treatment R0264 already established for CLR's/NOT's own
  secondary sizes. 4 tests.

12 tests total.

### No pre-existing tests required updating

`grep`'d the entire test tree for all three of this Release's own new
MATCH values (`0x0C00`, `0x0C40`, `0x0C80`) before writing any test
code: zero collisions with any existing literal opcode construction.

## Address planning

New CMPI tests use the `0x300`-`0x3C0` opcode-PC range (previously
unused by this file's own pre-existing tests), placed after every
pre-existing section's own address range to avoid any collision.

## Regression validation

Every pre-R0265 test file OTHER than `test_cpu_cmp.c` requires **zero
source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0265 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_cmp` is extended in place, not forked — only the `verify`
target's own descriptive `COMMENT`/echo string was updated to mention
CMPI's own new coverage.
