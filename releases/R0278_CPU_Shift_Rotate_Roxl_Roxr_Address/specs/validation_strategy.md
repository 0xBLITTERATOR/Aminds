# Technical Specification — Validation Strategy
Release: R0278_CPU_Shift_Rotate_Roxl_Roxr_Address

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_roxl.c` and `test_cpu_roxr.c` — each extended in place, 15 new tests

Following the CLR/NOT/ASL/ASR-established convention of a full
battery on the richest form (AI) with lighter representative coverage
elsewhere:

- **AI (full battery)**: basic correctness (with an explicit
  write-back confirmation via a post-execution memory read), the OLD
  X value genuinely consumed as an INPUT to the rotate (a dedicated
  differentiator test distinguishing this from every other Shift/
  Rotate memory-form Release), the NEW X = C relationship confirmed
  as an OUTPUT, V unconditionally clear, a single fallible destination
  read tested, full isolation via poisoning, system byte unaffected,
  does-not-misdecode-the-adjacent-direction-bit-or-type-field,
  determinism. 9 tests.
- **PI/PD/DI/IX/AW/AL**: one basic-correctness test each. 6 tests.

15 tests per file, 30 total.

### No pre-existing tests required updating

`grep`'d the entire test tree for all fourteen new MATCH values
before writing any test code: zero collisions with any existing
literal opcode construction.

## Address planning

New ROXL.W/ROXR.W memory-form tests reuse the identical `0x100`-`0x1F0`
opcode-PC range, with destination memory at `0x300`-`0x314` and
`0x2FE` for the predecrement form — the same range convention every
Shift/Rotate memory-form test file since R0275 has established.

## Regression validation

Every pre-R0278 test file OTHER than `test_cpu_roxl.c` and
`test_cpu_roxr.c` requires **zero source edits** — verified via
`git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0278 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_roxl` and `test_cpu_roxr` are each extended in place, not
forked — only the `verify` target's own descriptive `COMMENT`/echo
strings were updated to mention the new memory-form coverage.

## Family closure confirmation

With this Release frozen, a full sweep confirms ASL (R0245/R0249/
R0258/R0259/R0275), ASR (R0245/R0249/R0258/R0259/R0275), LSL (R0246/
R0250/R0258/R0259/R0276), LSR (R0246/R0250/R0258/R0259/R0276), ROL
(R0247/R0251/R0258/R0259/R0277), ROR (R0247/R0251/R0258/R0259/R0277),
ROXL (R0248/R0252/R0258/R0259/R0278), and ROXR (R0248/R0252/R0258/
R0259/R0278) each have: Dn-only forms (both count forms, all three
sizes), and all seven data-alterable `.W` memory forms. The
eight-mnemonic Shift/Rotate memory-form effort is closed.
