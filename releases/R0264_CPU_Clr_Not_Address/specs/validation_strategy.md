# Technical Specification — Validation Strategy
Release: R0264_CPU_Clr_Not_Address

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

### `tests/machine/test_cpu_clr.c` — extended in place, 20 new tests

Following the lighter-touch-on-later-forms convention already
established by the Bit Manipulation family's own memory-form test
files (a full battery on the FIRST form, AI, with each subsequent form
getting one or two representative tests, since the addressing
computation itself is already fully proven elsewhere):

- **AI (full battery, `.L`)**: basic correctness, clears regardless of
  the prior memory value (four representative priors), V/C
  unconditionally cleared, X unaffected (set and clear), system byte
  unaffected, the read-failure test (with its own explicit
  black-box-limitation note), targets-correct-memory-only (poisons
  adjacent bytes AND every register, confirms isolation), does-not-
  misdecode-the-Dn-form, determinism. 10 tests.
- **PI/PD/DI/IX/AW/AL (`.L` only)**: one basic-correctness test each,
  confirming the correct effective address, the correct address-
  register side effect where applicable (postincrement/predecrement),
  and the cleared result. 6 tests.
- **AI at `.B`/`.W`**: one basic-correctness test and one
  does-not-misdecode-sibling-sizes test per size. 4 tests.

### `tests/machine/test_cpu_not.c` — extended in place, 20 new tests

The same structure, adapted for NOT's own genuine read-modify-write
compute step: the AI battery additionally includes
`complements_all_bits`, `sets_n_for_negative_result`, and `sets_z_for_
zero_result` in place of CLR's own "clears regardless of prior value"
test (since NOT's own result genuinely depends on the prior value).

### No pre-existing tests required updating

`grep`'d the entire test tree for all forty-two of this Release's own
new MATCH values (`0x4210`-`0x4239`, `0x4250`-`0x4279`, `0x4290`-
`0x42B9`, `0x4610`-`0x4639`, `0x4650`-`0x4679`, `0x4690`-`0x46B9`)
before writing any test code: zero collisions with any existing
literal opcode construction anywhere in `tests/machine/*.c`. The two
pre-existing tests probing CLR's/NOT's own illegal An-direct mode
(`0x4288`/`0x4688`) were individually re-examined against this
Release's own new mode range (010-110, plus 111 sub-forms 000/001) and
confirmed to remain outside it — mode 001 (An-direct) is not, and
never will be, one of CLR's/NOT's own legal destination forms.

## Address planning

New memory-form tests in both files use the `0x100`-`0x270` opcode-PC
range (previously unused by either file's own pre-existing tests,
which occupy `0x10`-`0xE0`) and the `0x2FF`-`0x314` destination-memory
range, with the read-failure test's own destination deliberately
placed at `0x3FE` (4 bytes from Memory's own 1024-byte boundary) to
trigger `AM_ERROR_INVALID_ARGUMENT` on the long-word read.

## Regression validation

Every pre-R0264 test file OTHER than `test_cpu_clr.c`/`test_cpu_not.c`
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0264 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_clr`/`test_cpu_not` are extended in place, not forked — only
the `verify` target's own descriptive `COMMENT`/echo strings were
updated to mention the new memory-form coverage.
