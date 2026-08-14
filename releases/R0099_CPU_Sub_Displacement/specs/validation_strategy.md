# Validation Strategy — R0099

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 26 new test
functions (52 new checks, 922 total in the suite), covering:

- basic difference value correctness, using the effective address
  (base + displacement), not the base alone;
- positive and negative (sign-extended) displacements computing the
  correct effective address;
- zero displacement behaving identically to R0087's own plain indirect
  at the value level, while still requiring the extension-word fetch
  and the `pc += 4` advancement;
- the base address register left completely unchanged (no auto-modify
  side effect);
- full isolation across D and A registers via `poison_registers`;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on both set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed in both user mode (usp) and supervisor mode
  (ssp), with no auto-modify side effect;
- both fallible reads (extension word, effective address) tested
  independently, each confirmed to leave `cpu` completely unchanged
  and `pc` NOT advanced on failure;
- non-collision against SUB.L (An),Dn (R0087), SUB.L (An)+,Dn (R0091),
  SUB.L -(An),Dn (R0095), SUB.L Dn,Dn (R0011), and SUBA.L's own
  opmode-111 shape;
- determinism/repeatability, including a repeated-N-times test.

One test-authoring bug was found and fixed during Gate 4: the
`repeated_n_times_is_reproducible` test's own `pc` advancement check
was copy-adapted from a Predecrement template (`pc += 2` per
instruction) rather than this mechanism's own `pc += 4` per
instruction (opcode word plus extension word). Fixed before the first
successful full verify run — not a defect in `handle_sub_l_di_dn`.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
