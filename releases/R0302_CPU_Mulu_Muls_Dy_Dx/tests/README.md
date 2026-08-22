# R0302 — Test Contribution

**New file:** `tests/machine/test_cpu_mulu_muls.c`, 34 checks across
17 test functions, bundling both mnemonics in one file following
`test_cpu_exg.c`'s own precedent. See `specs/validation_strategy.md`
for the full breakdown.

**Corrected file** (canary-opcode migration, part of this Release's
own scope): `tests/machine/test_cpu_and.c` — all 49 sites using
`OPCODE_AND_OPMODE_011_SHAPE` (`0xC0C0`) moved from asserting
`AM_ERROR_OPCODE_NOT_IMPLEMENTED` to asserting the real `MULU.W
D0,D0` result, the ninth correction of this kind (R0018, R0280,
R0294, R0295, R0296, R0297, R0301). No test COUNT changed; only the
assertion each of the 49 sites makes.
