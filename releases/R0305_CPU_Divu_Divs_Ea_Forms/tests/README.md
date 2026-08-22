# R0305 — Test Contribution

**Extended file (not forked):** `tests/machine/test_cpu_divu_divs.c`,
60 new checks across 21 new test functions (121 checks total),
following `test_cpu_mulu_muls.c`'s own R0302 -> R0303 growth pattern.
See `specs/validation_strategy.md` for the full breakdown, including
the self-caught address-range bug and its correction.

**Corrected files** (canary-opcode migration, NOT new coverage):
`tests/machine/test_cpu_instruction_cycle.c` and
`tests/machine/test_cpu_exception.c` — both moved their own
"legally-defined-but-undecoded" canary opcode from DIVU.W (A0),D0
(`0x80D0`, now real) to DIVU's own permanently-excluded An-direct
slot (`0x80C8`), the ninth correction of this kind (R0018, R0280,
R0294, R0295, R0296, R0297, R0301, R0304). No test COUNT changed in
either file; only the literal opcode value and its own surrounding
comments.
