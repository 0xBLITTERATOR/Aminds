# Technical Specification — Validation Strategy
Release: R0259_CPU_Shift_Rotate_Register_Byte_Word

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Pre-implementation numerical verification (Gate 0, before any handler code)

A standalone C program (`verify_shift_reg_bw.c`, written to the
session scratchpad and deleted after use, per the project's own
established discipline) cross-checked every one of the eight
mnemonics' own closed-form register-count formula, generalized to
`.B`/`.W` widths by substitution from the already-proven `.L` formula
(R0249-R0252), against an independent bit-by-bit "long way" reference
implementation. Coverage: 8 mnemonics × 2 widths (8, 16) × nineteen
representative count values (0, 1, 2, 6, 7, 8, 9, 14, 15, 16, 17, 24,
31, 32, 33, 40, 48, 56, 63 — chosen to bracket every mnemonic's own
critical thresholds: `width-1`, `width`, `width+1`, and the periodic-
reduction multiples for ROL/ROR/ROXL/ROXR) × nine operand patterns ×
both `X`-starting-states = 5472 cases. Zero mismatches on the first
run — no formula required correction, unlike R0258's own ASL.B
width-boundary UB fix.

## Host-Side Automated Validation

All eight `tests/machine/test_cpu_{asl,asr,lsl,lsr,rol,ror,roxl,
roxr}.c` files EXTENDED IN PLACE (not forked), same dependency-free
`[PASS]`/`[FAIL]` style as every prior suite. Each mnemonic receives a
`.B` and a `.W` battery (14-16 tests each):

- **returns_ok_and_advances_pc**: basic `AM_OK` + `pc += 2`.
- **preserves_upper_N_bits_of_destination**: the two-sided
  partial-width idiom's own core guarantee, restated for the
  register-count form.
- **count_zero_leaves_destination_completely_unchanged** (ASL/ASR/
  LSL/LSR only — ROL/ROR/ROXL/ROXR's own `orig_shift == 0` case is
  folded into their own multi-value width-boundary test instead, since
  it is one instance of the same underlying "value no-op" behavior
  those mnemonics already exhibit at other `orig_shift` values too).
- **The mnemonic-specific width-boundary test(s)** — see below, the
  genuinely new content this Release adds beyond mechanically
  restating R0249-R0252's own `.L` battery at a narrower width.
- **count_register_masked_to_six_bits**: confirms the SAME 6-bit mask
  as `.L`, unnarrowed for the byte/word destination.
- **targets_correct_registers_only**: the standard full-register-file
  isolation check, including confirming the count-source register
  itself is unmodified.
- **does_not_misdecode_quick_form_or_&lt;sibling-size&gt;_r_shaped_opcode**:
  confirms the register-count handler doesn't accidentally match a
  quick-count-shaped opcode (bit 5 = 0) or a sibling-size
  register-count opcode, using operand values chosen to produce
  OBSERVABLY different results under the wrong handler.
- **is_deterministic_across_instances**: the standard two-independent-
  instance byte-for-byte comparison.

### Mnemonic-specific width-boundary test design (the genuinely new content this Release adds)

- **ASL.B/.W, LSL.B/.W**: one test with two sub-cases — `count ==
  width` (collapses with `C`/`X` from a fixed bit of the original
  value) and `count > width` (collapses with `C`/`X` unconditionally
  clear, positively distinguishing the exact-count gate from a naive
  "any large count clears" implementation).
- **LSR.B/.W**: the same two-sub-case shape, mirrored for the
  rightward direction (checking bit `width-1` instead of bit 0).
- **ASR.B/.W**: one test with two sub-cases per sign — `count ==
  width` and a count FAR beyond width (e.g. 30 for `.B`, 50 for `.W`)
  — both giving the IDENTICAL result, positively demonstrating ASR's
  own unconditional-on-sign collapse is NOT gated on the exact count,
  unlike ASL/LSL/LSR's own sibling test in the same Release.
- **ROL.B/.W, ROR.B/.W**: one test with TWO distinct `orig_shift`
  values that both reduce to `effective_shift == 0` (e.g. 8 and 40 for
  `.B`; 16 and 48 for `.W`), each with a DIFFERENT operand, confirming
  both that the value-no-op behavior recurs at multiple points and
  that `C` is freshly recomputed (not stale) at each one.
- **ROXL.B/.W, ROXR.B/.W**: the same two-distinct-`orig_shift`-values
  shape as ROL/ROR, but confirming the DIFFERENT `C` rule (mirrors `X`,
  never freshly recomputed from a rotated bit) at each value.

## Address planning

Each file's own new register-count `.B`/`.W` section uses a fresh
sequential address range (`0x200-0x330`) distinct from that file's own
pre-existing quick-count-`.L`, register-count-`.L`, and quick-count-
`.B`/`.W` ranges, avoiding any need to renumber existing tests.

## Regression validation

Every pre-R0259 test file OTHER than the eight Shift/Rotate files
requires **zero source edits** — verified via `git diff --stat`.

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0259 code.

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

## MILESTONE: full-suite regression confirms the Dn-destination Shift/Rotate grid's own complete coverage

The `verify` target's own full run, executed after this Release's own
changes, exercises Shift/Rotate across all 8 mnemonics, both count
forms, and all 3 sizes together for the first time as a fully
completed Dn-destination grid — zero regressions observed.
