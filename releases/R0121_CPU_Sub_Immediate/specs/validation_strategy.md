# Validation Strategy — R0121

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 20 new test
functions (36 new checks, 2079 total in the suite), covering:

- basic difference value correctness, reading the immediate value
  directly from the extension words (no effective address at all);
- full isolation confirming EVERY A register/usp/ssp is completely
  untouched — no register operand of any role whatsoever;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on the set path;
- system byte unaffected;
- the SINGLE fallible read (the immediate value itself) tested — no
  "effective address read failure" category exists for this
  mechanism;
- non-collision against all nine prior SUB addressing-mode mechanisms
  (plain indirect R0087, Postincrement/Predecrement/Displacement/
  Indexed/Absolute Short/Absolute Long/PC-relative Displacement/
  PC-relative Indexed), SUB.L Dn,Dn (R0011), and SUBA.L's own
  opmode-111 shape — the largest such proof in SUB's own history;
- determinism across independently-executed instances;
- N-times-repeated reproducibility (accumulator pattern).

**Zero test-authoring bugs — all 20 new tests passed on the first full
build/test run.**

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
