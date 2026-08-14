# Validation Strategy — R0096

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 21 new test
functions (46 new checks, 707 total in the suite), covering:

- basic difference value correctness, and that Memory (not Dn)
  receives the result;
- the decrement-before-access ordering, confirmed via a dedicated
  test with distinct values at the original and new (decremented)
  addresses;
- write-back-only-on-success on both fallible operations (read
  failure and write failure), each confirmed to leave `cpu` completely
  unchanged, including the address register NOT being decremented;
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on both set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed in both user mode (usp) and supervisor mode
  (ssp);
- non-collision against SUB.L Dn,(An) (R0088), SUB.L Dn,(An)+ (R0093),
  and SUBA.L's own opmode-111 shape;
- determinism/repeatability.

Two test-authoring bugs were found on the first full verify run and
fixed before the freeze (see `tests/README.md` for details) — both
were literal-value mistakes in the test file itself, not defects in
`handle_sub_l_dn_pd`. After both fixes, all 21 tests passed with zero
further failures.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
