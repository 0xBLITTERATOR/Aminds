# Validation Strategy — R0105

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 26 new test
functions (49 new checks, 1192 total in the suite), covering:

- basic difference value correctness, using the three-term effective
  address (base + index + displacement);
- a word-sized index register, confirmed to sign-extend only its own
  low 16 bits and discard the upper 16 bits;
- a long-sized index register, confirmed via direct contrast (the SAME
  register value, only the size bit flipped) to use the full 32-bit
  value instead;
- an address register used as the index (not just a data register);
- sign-extension of a negative 8-bit displacement;
- zero index and zero displacement behaving identically to plain
  indirect at the value level;
- the base and index address registers left completely unchanged (no
  auto-modify side effect);
- full isolation across D and A registers via `poison_registers`,
  including confirming the index register itself is untouched;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on the set path;
- system byte unaffected;
- A7 aliasing confirmed for BOTH the base role and the index role
  independently, in both privilege modes — four distinct tests;
- both fallible reads (extension word, effective address) tested
  independently;
- non-collision against SUB.L (An),Dn (R0087), SUB.L (d16,An),Dn
  (R0099), SUB.L Dn,Dn (R0011), and SUBA.L's own opmode-111 shape;
- determinism/repeatability, including a repeated-N-times test.

All 26 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
