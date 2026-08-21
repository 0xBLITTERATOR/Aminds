# Technical Specification — Validation Strategy
Release: R0254_CPU_Bit_Manipulation_Memory_Ea

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

Four files EXTENDED IN PLACE (not forked), same dependency-free
`[PASS]`/`[FAIL]` style as every prior suite. Each mnemonic receives
12 new tests (2 per submode × 6 submodes):

- **Post-Increment**: basic test (correct bit operation at the
  pre-increment address, then `An` incremented by 1) + failure test
  (destination read fails, `An` left completely uncommitted).
- **Pre-Decrement**: basic test (`An` decremented by 1 BEFORE the
  read, correct bit operation at the resulting address) + failure test
  (decrementing from address `0` wraps to an invalid address, `An`
  left completely uncommitted).
- **Displacement**: basic test (address = `An` + 16-bit signed
  displacement, correct bit operation, `pc += 4`) + failure test
  (displacement extension-word read fails).
- **Indexed**: basic test (address = `An` + index register + 8-bit
  signed displacement, correct bit operation, `pc += 4`) + failure
  test (brief extension-word read fails).
- **Absolute Short**: basic test (16-bit sign-extended absolute
  address, correct bit operation, `pc += 4`) + failure test
  (extension-word read fails).
- **Absolute Long**: basic test (32-bit absolute address, correct bit
  operation, `pc += 6`) + failure test (address-word read fails).

29 checks per mnemonic (each basic test carries 2-3 checks; each
failure test carries 2), 116 new checks total across 48 new tests.
NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Why this Release's own validation is lighter per submode than R0253's own

See `accuracy_classification.md` for the full argument: R0253 already
proved the modulo-8 formula, the Z-flag convention, N/V/C non-effect,
and the dispatch mechanism's own correctness once; those facts do not
vary by addressing submode, so re-proving them 24 times (once per
submode/mnemonic combination) would be redundant repetition, not
genuine additional coverage. What genuinely varies per submode - the
address computation itself and the submode's own specific failure
path - is what each new test battery targets.

## Address planning

Opcode addresses use a fresh sequential range per submode
(`0x1C0-0x246`) within each file, continuing directly from that file's
own R0253 range. Destination byte addresses use a region (`0x300`
onward) distinct from R0253's own `0x200` region, aiding readability
even though each test's own fresh `am_memory_t` instance makes
cross-test interference impossible regardless. Extension-word/address-
word failure tests reuse the project's own established `0x3FE` opcode-
placement convention (one byte short of `AM_MEMORY_INTERIM_SIZE`,
forcing the extension read to cross the 1024-byte boundary).

## Proactive collision check: zero collisions found

`grep`'d the entire header/source tree for all 24 of this Release's
own new opcode values BEFORE writing any code.

## Regression validation

Every pre-R0254 test file OTHER than the four Bit Manipulation files
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0254 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets; echo strings deliberately avoid special shell characters

`test_cpu_btst`/`test_cpu_bchg`/`test_cpu_bclr`/`test_cpu_bset` are
extended in place, not forked — only the `verify` target's own
descriptive echo strings were updated. Learning directly from R0253's
own Gate 4 fix (which itself reused R0241's own lesson), the wording
chosen here ("all Memory ea forms") avoids angle brackets AND
parentheses from the outset, requiring no reactive fix this time.
