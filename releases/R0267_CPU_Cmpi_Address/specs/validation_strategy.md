# Technical Specification — Validation Strategy
Release: R0267_CPU_Cmpi_Address

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### New file: `tests/machine/test_cpu_cmpi.c`

Same dependency-free `[PASS]`/`[FAIL]` style as every prior suite,
following the CLR/NOT-established convention of a full battery on the
richest form (AI, at `.L`) with lighter representative coverage
elsewhere:

- **AI at `.L` (full battery)**: basic correctness, does-not-write-
  back (using an operand pair whose difference is nonzero), CMP's own
  already-established V-flag boundary reused verbatim, TWO
  independently fallible reads each tested separately (immediate-
  read-failure and destination-read-failure, since this is the first
  handler shape with two sequential fallible memory operations of
  genuinely different kinds), full isolation via poisoning (no
  register AND no memory location is ever touched), system byte
  unaffected, does-not-misdecode-the-Dn-form, determinism. 9 tests.
- **PI/PD/DI/IX/AW/AL at `.L`**: one basic-correctness test each,
  PLUS a dedicated extension-word-ordering proof on the DI form
  specifically (the first form in the addressing sequence that
  combines an immediate with an ea extension word). 7 tests.
- **AI at `.B`/`.W`**: one basic-correctness test and one
  does-not-misdecode-sibling-sizes test per size. 4 tests.

20 tests, 61 checks total.

### The extension-word-ordering proof, in detail

`test_cmpi_l_di_extension_word_ordering` places immediate `= 5` at
`pc+2` (the correct location under the derived ordering) and
displacement `= 0x10` at `pc+6` (right after the immediate), then sets
memory at the CORRECT effective address (`A0+0x10`) to the value `5`
while deliberately leaving the address a WRONG ordering would compute
(`A0+5`) at its own zero default. The correct ordering produces `Z=1`
(comparing `5` against `5`); a swapped ordering would produce `Z=0`
(comparing `0` against `0x10`). This gives an unambiguous pass/fail
signal that only the correct ordering satisfies.

### No pre-existing tests required updating

`grep`'d the entire test tree for all twenty-one new MATCH values
before writing any test code: zero collisions with any existing
literal opcode construction.

## Address planning

`test_cpu_cmpi.c`'s own tests use the `0x100`-`0x240` opcode-PC range,
with destination memory at `0x300`-`0x314` and `0x2FC`-`0x304` for the
predecrement form.

## Regression validation

Every pre-R0267 test file requires **zero source edits** — verified
via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0267 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: one new build target

`test_cpu_cmpi` is a genuinely new executable — `add_executable`/
`target_link_libraries`/`add_test` entries added, plus the `verify`
target's own `COMMAND`/`COMMENT`/`DEPENDS` wiring updated.
