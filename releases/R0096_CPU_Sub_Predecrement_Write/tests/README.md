# Tests — R0096

`tests/machine/test_cpu_sub.c` is extended in place. 21 new test
functions were added under the `/* ===================== SUB.L
Dn,-(An) (R0096) ===================== */` section header, registered
in `main()`, and the header printf string was updated to mention
R0096.

New helper: `sub_l_dn_pd_opcode(unsigned src, unsigned dst_an)`.

No other test file in `tests/machine/` was modified by this Release.

## Test-authoring bugs found and fixed during Gate 4

Two bugs surfaced on the first full `cmake --build build --target
verify` run, both literal-value mistakes copy-adapted from ADD's own
R0067 test set without accounting for SUB's non-commutative
subtraction (`result = dst - src`, where `dst` is the OLD Memory value
and `src` is Dn):

1. `test_sub_l_dn_pd_does_not_misdecode_dn_ai_shape` and
   `test_sub_l_dn_pd_does_not_misdecode_dn_pi_shape` originally set
   `D1 = 7` (source) against an old Memory value of `4`, expecting
   `written == 3`. Since subtraction is not commutative, the actual
   result is `4 - 7`, not `3`. Fixed by swapping the operand values so
   `D1 = 4` and the old Memory value is `7`, giving `7 - 4 = 3` as
   intended.
2. `test_sub_l_dn_pd_targets_correct_registers_only` used a plain
   literal (`9`) for the old Memory value against `poison_registers`'
   own poisoned `D5 = 0xDEAD0005`, expecting `written == 4`. This does
   not hold for arbitrary literals against a poisoned register — the
   established pattern (already used correctly at R0088's own
   analogous test) is to set the old Memory value to
   `<poisoned_value> + <desired_result>`, i.e. `0xDEAD0005u + 4u`, so
   that `dst - src` lands exactly on the intended `4`. Fixed by
   adopting that pattern.

Both were caught by the test suite itself before any freeze — no
defect in `handle_sub_l_dn_pd` was involved in either case.

Run via `cmake --build build --target verify`, or directly:

```
build/test_cpu_sub
```
