# Technical Specification — Validation Strategy
Release: R0273_CPU_Eori_Address

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_eori.c` — extended in place, 19 new tests

Following the CLR/NOT/CMPI/ADDI/SUBI/ANDI/ORI-established convention
of a full battery on the richest form (AI, at `.L`) with lighter
representative coverage elsewhere:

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

19 tests, matching ORI's own R0272 structure exactly with `^`
substituted for `|`.

### No pre-existing tests required updating

`grep`'d the entire test tree for all twenty-one new MATCH values
before writing any test code: zero collisions, including zero
textual data-literal false positives (unlike ORI's own R0272 check,
which surfaced two harmless comment mentions).

## Address planning

New EORI memory-form tests reuse the identical `0x100`-`0x230`
opcode-PC range, with destination memory at `0x300`-`0x314` and
`0x2FC` for the predecrement form — the same ranges every prior
memory-form test file already established.

## Regression validation

Every pre-R0273 test file OTHER than `test_cpu_eori.c` requires
**zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0273 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_eori` is extended in place, not forked — only the `verify`
target's own descriptive `COMMENT`/echo string was updated to mention
the new memory-form coverage.

## Family closure confirmation

With this Release frozen, a full sweep confirms ADDI (R0266/R0269),
SUBI (R0266/R0270), ANDI (R0266/R0268/R0271), ORI (R0266/R0268/R0272),
and EORI (R0266/R0268/R0273) each have: Dn-only forms (all three
sizes), all seven data-alterable memory forms (all three sizes), and
— for ANDI/ORI/EORI specifically — the `#imm,CCR` register-direct
form. The five-mnemonic immediate memory-form effort is closed.
