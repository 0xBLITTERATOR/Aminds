# R0304 — Test Contribution

**New file:** `tests/machine/test_cpu_divu_divs.c`, 61 checks across
23 test functions, bundling both mnemonics in one file following
`test_cpu_mulu_muls.c`'s own precedent, combined with
`test_cpu_chk.c`'s own trap-test setup technique (a valid vector-5
table entry plus sufficient `ssp` room). See
`specs/validation_strategy.md` for the full breakdown.

**Corrected files** (canary-opcode migration and misdecode-regression
adjustment, NOT new coverage):

- `tests/machine/test_cpu_instruction_cycle.c` and
  `tests/machine/test_cpu_exception.c` — both moved their own
  "legally-defined-but-undecoded" canary opcode from DIVU.W Dy,Dx
  (`0x80C0`, now real) to `DIVU.W (A0),D0` (`0x80D0`), the eighth
  correction of this kind (R0018, R0280, R0294, R0295, R0296, R0297,
  R0301). No test COUNT changed in either file; only the literal
  opcode value and its own surrounding comments.
- `tests/machine/test_cpu_or.c` — all 51 dedicated
  `test_or_*_does_not_misdecode_opmode_011_shaped_opcode` functions
  corrected: each now poisons `D0` to `5` before executing the opcode
  (so `DIVU.W D0,D0` divides `5/5` cleanly rather than dividing by
  zero) and asserts `AM_OK` plus the computed result. No test COUNT
  changed; each function still contributes exactly 3 checks (was 2).
