# Validation Strategy — R0107

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 48 new test
functions (24 per size, 94 new checks, 1343 total in the suite),
covering per size:

- basic difference value correctness, using the three-term effective
  address (base + index + displacement);
- narrow-width correctness: destination's own upper bits preserved
  (genuine narrow read/write, not a wider access masked down);
- sign-extension of a negative 8-bit displacement;
- an address register used as the index (not just a data register);
- the base and index address registers left completely unchanged (no
  auto-modify side effect);
- full isolation across D and A registers via `poison_registers`,
  including confirming the index register itself is untouched;
- N/Z boundary conditions;
- a four-quadrant V/C (borrow/overflow) boundary matrix, plus the
  dedicated ordinary-borrow CCR test SUB's own byte/word template
  (R0101) established;
- X mirrors C on both the set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed for BOTH the base role and the index role
  independently, in both privilege modes — four distinct tests;
- both fallible reads (extension word, effective address) tested
  independently;
- non-collision against SUB.L (d8,An,Xn),Dn (R0105, the same ea-mode
  at a different opmode) and SUB.B/W (An),Dn (R0089, the same opmode
  at a different ea-mode);
- determinism/repeatability, including a repeated-N-times test.

All 48 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
