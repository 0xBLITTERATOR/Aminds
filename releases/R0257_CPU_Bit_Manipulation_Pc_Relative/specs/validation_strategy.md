# Technical Specification — Validation Strategy
Release: R0257_CPU_Bit_Manipulation_Pc_Relative

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_btst.c` EXTENDED IN PLACE (not forked), same
dependency-free `[PASS]`/`[FAIL]` style as every prior suite. Twelve
new tests, 25 new checks:

- **PCDI (register form)**: base-address proof (3 checks: `AM_OK`,
  `pc` advances by 4, correct destination bit via the extension
  word's own address as base) + destination-read failure (2 checks) +
  non-misdecode against a real AL-shaped opcode (2 checks).
- **PCIX (register form)**: base-address proof (3 checks) +
  destination-read failure (2 checks) + determinism (1 check).
- **IMM_PCDI (immediate form)**: base-address proof using
  deliberately mismatched bit-number/displacement values (3 checks) +
  bit-number extension-word failure (2 checks).
- **IMM_PCIX (immediate form)**: base-address proof using deliberately
  mismatched bit-number/index values (3 checks) + bit-number
  extension-word failure (2 checks).
- **Non-misdecode (immediate vs. register form)**: a register-form-
  shaped opcode still decodes through its own handler (2 checks).

NULL/uninitialized-argument handling not duplicated — already fully
covered by `test_cpu_instruction_cycle.c`. `test_cpu_bchg.c`/
`test_cpu_bclr.c`/`test_cpu_bset.c` are NOT touched — none of those
three mnemonics has a PC-relative form.

## Why the immediate-form tests use deliberately mismatched numeric values

Mirrors R0255's/R0256's own ordering-proof test design: the IMM_PCDI
test uses bit number `2` with displacement `16`, and the IMM_PCIX test
uses bit number `0` with an index/displacement combination summing to
`20`. An implementation that incorrectly computed the PC-relative base
from the bit-number word's own address (`pc + 2`) instead of the
displacement/brief word's own address (`pc + 4`) — a subtle,
plausible-looking bug given the register form's own `pc + 2`
convention — would compute a wrong destination address and therefore
read the wrong byte, producing an observably wrong `Z` flag rather
than coincidentally passing.

## Address planning

Opcode addresses use a fresh sequential range (`0x150-0x1D2`) within
`test_cpu_btst.c`, continuing directly from the file's own prior
ranges. Destination byte addresses are computed as the base address
plus the test's own displacement/index, landing in the same low
region already used by earlier PC-relative-adjacent tests in this
file. Failure-path tests use an out-of-bounds displacement/index value
(pushing the computed address past `AM_MEMORY_INTERIM_SIZE`) rather
than the file's own `0x3FE` opcode-placement convention, since the
failure under test here is the DESTINATION read, not an extension-word
read — the extension word itself is always present and valid in these
tests, isolating the failure to the address computation's own
downstream effect, matching the same distinction already drawn between
`_pi_read_failure`-style tests (invalid address) and
`_di_extension_word_read_failure`-style tests (missing extension word)
elsewhere in this file. Bit-number extension-word failure tests (the
immediate form) reuse the `0x3FE` convention directly, since that
failure genuinely is an extension-word read.

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for `0x013A`/`0x013B`/`0x083A`/
`0x083B` BEFORE writing any code.

## Regression validation

Every pre-R0257 test file OTHER than `test_cpu_btst.c` requires
**zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0257 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

`test_cpu_btst` is extended in place, not forked — only the `verify`
target's own `COMMENT` acceptance-range wording updated.

## MILESTONE: full-suite regression confirms Bit Manipulation's own complete coverage

The `verify` target's own full run, executed after this Release's own
changes, exercises Bit Manipulation across both bit-number sources,
every data-alterable destination mode, AND BTST's own PC-relative
control addressing together for the first time as a fully completed
family — zero regressions observed.
