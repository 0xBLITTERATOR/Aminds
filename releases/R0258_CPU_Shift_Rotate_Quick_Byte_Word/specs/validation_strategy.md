# Technical Specification — Validation Strategy
Release: R0258_CPU_Shift_Rotate_Quick_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Pre-implementation numerical verification (Gate 0, before any handler code)

A standalone C program (`verify_shift_bw.c`, written to the session
scratchpad and deleted after use, per the project's own established
discipline) cross-checked every one of the eight mnemonics' own
closed-form quick-count formula, generalized to `.B`/`.W` widths by
literal substitution from the already-proven `.L` formula, against an
independent bit-by-bit "long way" reference implementation. Coverage:
8 mnemonics x 2 widths (8, 16) x count 1-8 x nine representative
operand patterns x both `X`-starting-states = 2304 cases. This
surfaced exactly one mismatch category (ASL.B at `data == 8`, see
`specs/shift_rotate_quick_byte_word_semantics.md`) - traced first to a
bug in the REFERENCE's own V-flag check (an off-by-one in when the
sign-change check ran relative to each single-bit shift step, fixed
first), then to the genuine UB hazard in the closed-form formula
itself (fixed second, confirmed against Musashi's own source). Zero
mismatches remained after both fixes, across all 2304 cases.

## Host-Side Automated Validation

All eight `tests/machine/test_cpu_{asl,asr,lsl,lsr,rol,ror,roxl,
roxr}.c` files EXTENDED IN PLACE (not forked), same dependency-free
`[PASS]`/[FAIL]` style as every prior suite. Each mnemonic receives a
`.B` and a `.W` battery (13 tests each for seven mnemonics, 15 for
ASL which carries one extra dedicated boundary test):

- **returns_ok_and_advances_pc**: basic `AM_OK` + `pc += 2`.
- **preserves_upper_N_bits_of_destination**: the two-sided
  partial-width idiom's own core guarantee.
- **data_field_zero_means_eight** (or the mnemonic-specific boundary
  variant - see below): the "field=0 means 8" convention restated at
  the new width, INCLUDING the genuinely new width==data==8 case for
  `.B`.
- A mnemonic-specific CCR test (V-always-clear for ASR/LSL/LSR/ROL/
  ROR/ROXL/ROXR; V-and-C-together for ASL; X-untouched for ROL/ROR;
  old-X-rotates-in for ROXL/ROXR).
- **does_not_misdecode_&lt;sibling-size&gt;_shaped_opcode**: confirms the
  `.B` handler doesn't accidentally match a `.W`/`.L`-shaped opcode or
  vice versa, using operand values chosen to produce OBSERVABLY
  different results under the wrong handler.
- **is_deterministic_across_instances**: the standard two-independent-
  instance byte-for-byte comparison.

### Mnemonic-specific width==data==8 boundary tests (the ONLY genuinely new test category this Release introduces)

- **ASL.B**: `test_asl_b_data_eight_sets_v_whenever_original_nonzero_
  even_if_uniform` - uses `0xFF` specifically to distinguish the
  correct boundary formula from the naive (wrong) generalization.
- **ROL.B/ROR.B**: `test_{rol,ror}_b_data_eight_is_a_value_no_op_with_
  c_freshly_recomputed` - confirms the destination value is unchanged
  AND `C` is freshly computed from the correct original bit (bit 0 for
  ROL, bit 7 for ROR), not merely cleared.
- **ROXL.B/ROXR.B**: `test_{roxl,roxr}_b_data_eight_is_not_a_value_no_
  op` - confirms the destination value DOES change at this boundary,
  positively distinguishing ROX's own `width+1`-period behavior from
  ROL's/ROR's own `width`-period value no-op.

## Address planning

Each file's own new `.B`/`.W` section uses a fresh sequential address
range (`0x100-0x1C0`) distinct from that file's own pre-existing
quick-count and register-count ranges, avoiding any need to
renumber existing tests.

## Regression validation

Every pre-R0258 test file OTHER than the eight Shift/Rotate files
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0258 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds. This Release's Gate 4 evidence includes
an explicit `git diff` check on both files, plus `am_status.h`,
`am_memory.h`/`am_memory.c`.

## CMakeLists.txt: no new build targets

All eight Shift/Rotate test executables are extended in place, not
forked — only the `verify` target's own `COMMENT` acceptance-range
wording updated.

## Two test-authoring arithmetic errors, caught and fixed on first run

`test_asr_b_does_not_misdecode_asr_w_shaped_opcode` initially asserted
an incorrect expected value (`0x00007F80` instead of the correct
`0x0000FF80` for a sign-extending arithmetic right shift of `0xFF00`);
`test_roxl_b_data_eight_is_not_a_value_no_op` initially asserted an
incorrect hand-computed rotation result (`0x07` instead of the correct
`0xC1`). Both were my own arithmetic errors in deriving the expected
value by hand, not defects in the handlers under test (both handlers
had already passed the standalone numerical pre-verification against
an independent reference). Both were caught immediately by the
`[FAIL]` output on the very first build/test run of each file, and
corrected before proceeding.
