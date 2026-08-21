# Technical Specification — Validation Strategy
Release: R0266_CPU_Immediate_Register

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### Five new files, one per mnemonic, 13 tests each (65 total)

Each file follows the same structure, mirroring CMPI's own R0265
section in `test_cpu_cmp.c`:

- **`.L` (primary size)**: basic correctness, the mnemonic's own
  CCR-group-specific boundary test (ADDI/SUBI reuse ADD's/SUB's own
  already-established V/C boundary verbatim; ANDI/ORI/EORI confirm
  V/C unconditionally cleared), X-behavior tests (ADDI/SUBI: mirrors
  C, both set and clear states; ANDI/ORI/EORI: untouched, both set and
  clear states), immediate-read-failure leaves cpu completely
  unchanged, full-register-file isolation via poisoning, system byte
  unaffected, a does-not-misdecode test against the mnemonic's own
  structurally adjacent immediate-group neighbor, determinism. EORI's
  own file adds one extra test (`is_first_way_to_xor_immediate_into_a_
  register`) making its own genuinely-new-capability status concrete.
  9 tests (10 for EORI).
- **`.B`/`.W`**: one basic-correctness test and one
  does-not-misdecode-sibling-sizes test per size, mirroring the
  compact treatment R0264/R0265 already established for secondary
  sizes. 4 tests.

### Adjacency pairs chosen for the misdecode tests

ADDI (`0x06`) vs. SUBI (`0x04`, nearest lower neighbor); SUBI vs. ADDI
(nearest upper neighbor); ANDI (`0x02`) vs. ORI (`0x00`, nearest lower
neighbor); ORI vs. ANDI (nearest upper neighbor); EORI (`0x0A`) vs.
ADDI (`0x06`, nearest lower immediate-group neighbor, across the Bit
Manipulation family's own `0x08` gap). Each test constructs the
NEIGHBOR's own real opcode and confirms it still produces that
neighbor's own real effect, not the current file's own mnemonic's
effect.

### No pre-existing tests required updating, confirmed by observed behavior, not just grep

`grep`'d the entire test tree for all fifteen new MATCH values before
writing any test code. Because several of the new values (`0x0000`,
`0x0080`, `0x0400`) are also extremely common plain data-value
literals throughout the existing test tree, the grep's own raw hit
list could not by itself distinguish "this is a dispatched opcode
word" from "this is an unrelated data value." The full `cmake --build
build --target verify` run performed after implementation is the
actual evidence: if any pre-existing test had constructed one of these
fifteen values as a literal opcode expecting the PRIOR "not yet
implemented" behavior, it would have failed once this Release's own
real handlers started decoding there. Zero failures resulted.

## Address planning

Each new file's own tests use the `0x100`-`0x1D0` opcode-PC range,
independent per file (each test file is its own separate executable
with its own fresh `am_memory_t`, so no cross-file collision is
possible).

## Regression validation

Every pre-R0266 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0266 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: five new build targets

`test_cpu_addi`/`test_cpu_subi`/`test_cpu_andi`/`test_cpu_ori`/
`test_cpu_eori` are genuinely new executables — `add_executable`/
`target_link_libraries`/`add_test` entries added for all five, plus
the `verify` target's own `COMMAND`/`COMMENT`/`DEPENDS` wiring
updated.
