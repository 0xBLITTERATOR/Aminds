# Technical Specification — Validation Strategy
Release: R0271_CPU_Andi_Address

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_andi.c` — extended in place, 19 new tests

Following the CLR/NOT/CMPI/ADDI/SUBI-established convention of a full
battery on the richest form (AI, at `.L`) with lighter representative
coverage elsewhere:

- **AI at `.L` (full battery)**: basic correctness (with an explicit
  write-back confirmation via a post-execution memory read), V/C
  unconditionally cleared (reused verbatim from the Dn-only forms), X
  left untouched, TWO independently fallible reads each tested
  separately (immediate-read-failure, confirming both cpu AND memory
  are untouched; and destination-read-failure), full isolation via
  poisoning (confirming no register and no memory location outside
  the destination width is ever touched), system byte unaffected,
  does-not-misdecode-the-Dn-form, determinism. 9 tests.
- **PI/PD/DI/IX/AW/AL at `.L`**: one basic-correctness test each,
  each confirming the correct effective address, the correct address-
  register side effect where applicable (postincrement/predecrement
  applied AFTER the write succeeds), and the written-back result via
  a post-execution memory read. 6 tests.
- **AI at `.B`/`.W`**: one basic-correctness test and one
  does-not-misdecode-sibling-sizes test per size. 4 tests.

19 tests, matching ADDI's own R0269 and SUBI's own R0270 structure
exactly, minus the X-mirrors-C-specific tests those two Releases
needed (ANDI leaves X untouched entirely, so only ONE
"leaves-X-unaffected" test is needed here, not the two-state
when-set/when-clear pair ADDI's/SUBI's own arithmetic formula
required).

### No pre-existing tests required updating

`grep`'d the entire test tree for all twenty-one new MATCH values
before writing any test code: zero collisions with any existing
literal opcode construction.

## Address planning

New ANDI memory-form tests reuse the identical `0x100`-`0x230`
opcode-PC range, with destination memory at `0x300`-`0x314` and
`0x2FC` for the predecrement form — the same ranges CMPI's own R0267,
ADDI's own R0269, and SUBI's own R0270 test files already established.

## Regression validation

Every pre-R0271 test file OTHER than `test_cpu_andi.c` requires
**zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0271 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_andi` is extended in place, not forked — only the `verify`
target's own descriptive `COMMENT`/echo string was updated to mention
the new memory-form coverage.
