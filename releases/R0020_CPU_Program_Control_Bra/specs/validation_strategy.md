# Technical Specification — Validation Strategy
Release: R0020_CPU_Program_Control_Bra

## Objective
Define how this Release is validated, consistent with the Manifest's
Dual-Layer Validation Strategy (Sec 34.3), given that this Release
introduces no target-hardware code.

## Host-Side Automated Validation

`tests/machine/test_cpu_bra.c` (new file, new mnemonic, 28 checks
across 17 test functions):

- basic forward/backward byte-displacement branching
- byte-displacement boundary values: `+127` and `-128`
- the `0x00`-byte-triggers-word-extension rule, proven with a value
  that would produce an observably different (wrong) result if
  mishandled as a literal zero displacement
- forward/backward word-displacement branching (values outside any
  byte form's own range)
- word-displacement boundary values: `+32767` and `-32768` (the latter
  demonstrating genuine `uint32_t` wraparound, documented as correct
  32-bit modular arithmetic rather than avoided)
- the first handler-level failure path in the project: an
  out-of-range extension-word read, confirmed to both propagate
  `AM_ERROR_INVALID_ARGUMENT` and leave `cpu` completely unmodified
  (full `memcmp`, not just a `pc`-unchanged check)
- full register isolation (`poison_registers`): every D/A register,
  `usp`, and `ssp` unchanged - only `pc` changes
- `sr` byte-identical before and after - a stronger check than any
  prior instruction's own CCR test, since BRA touches zero flag bits
  at all, not just X or the system byte
- misdecode regressions: BSR-shaped (`0x6100`), and the lowest
  (`0x6200`, HI) and highest (`0x6F00`, LE) Bcc-shaped opcodes are all
  rejected, not misdecoded as BRA - proactively created now, the same
  pattern CMP.L (R0012) used for CMPA/CMPM before those mnemonics
  existed
- determinism across instances, and reproducibility across a 4-hop
  chained-BRA sequence (the first "repeated N times" test whose
  addresses are NOT a simple arithmetic sequence, since each BRA jumps
  non-sequentially to the next one in the chain)

NULL/uninitialized-argument handling not duplicated - already fully
covered by `test_cpu_instruction_cycle.c`.

## Regression validation

All fifteen prior test files require **zero source edits** - verified
via `git diff --stat` showing no changes. BRA's own opcode space
(`0x6000`-`0x60FF`) has never been touched by any prior test's
regression-opcode constants (a brand-new nibble, `0110`, never
exercised before this Release) - no cross-mnemonic correction category
applies here.

Total: 1100 checks passing across all sixteen suites (1072 pre-existing
+ 28 new).

## Static architectural check

`tests/check_no_dynamic_allocation.sh` (unchanged since R0002)
automatically covers the new R0020 code.

## Bare-Metal Target Validation

Not applicable to this Release. See `../target/NOT_APPLICABLE.md`.

## `am_machine.c`/`am_machine.h` — re-verified zero diff

ADR-0006 (R0004) still holds, 18th consecutive Release.

## The properties requiring hand-verification beyond automated testing

Per this Release's own Verification plan, the base-address rule
("opcode address + 2, regardless of displacement form") was
hand-traced against both `handle_bra`'s own code path and the
Motorola-derived source text during Gate 4, confirming the same base
is used whether `disp_byte != 0` or the word-extension path is taken -
a subtle enough rule (it would be easy to mistakenly add the extension
word's own 2 bytes to the base) that the automated boundary tests
alone were not treated as sufficient without this explicit trace,
mirroring the same "don't just trust that it compiles and passes"
discipline every prior boundary-matrix hand-verification has applied.
