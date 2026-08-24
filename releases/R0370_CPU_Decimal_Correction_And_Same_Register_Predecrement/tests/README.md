# R0370 — Tests

- `test_cpu_abcd_sbcd.c` — +5, including two **exhaustive** tests that
  walk all 10,000 valid-BCD operand pairs for ABCD and for SBCD and
  assert plain decimal arithmetic. The defined domain is now guarded by
  this repository's own suite, not only by an external instrument.
  Also: the double-carry case (`$0F + $0F = $24`, where the old
  algorithm gave `$14`), and the same-register predecrement for both.
- `test_cpu_addx_subx.c` — +2, the same-register predecrement at byte
  and word size, asserting both the address register's final value and
  that the two operands are distinct bytes.
- `tests/mcl68/mcl68_run.c` — the quarantine table and the `ALL_DONE`
  success terminator; frontier raised to its terminal 1,611,724.
