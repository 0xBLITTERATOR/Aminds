# Validation Strategy — R0106

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 26 new test
functions (57 new checks, 1249 total in the suite), covering:

- basic difference value correctness, using the three-term effective
  address (base + index + displacement) as the write-back target;
- an address register used as the index (not just a data register);
- the base and index address registers left completely unchanged (no
  auto-modify side effect);
- full isolation across D and A registers via `poison_registers`,
  including confirming the index register itself is untouched;
- N/Z boundary conditions;
- a full four-quadrant V/C (borrow/overflow) boundary matrix, plus the
  dedicated ordinary-borrow and normal-case CCR tests SUB's own
  write-direction template (R0100) established;
- X mirrors C on both the set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed for BOTH the base role and the index role
  independently, in both privilege modes — four distinct tests;
- all three sequential fallible Memory operations (extension word,
  destination read, destination write) tested independently, including
  the "no genuinely separate write-only failure" finding restated for
  this Release;
- non-collision against SUB.L (d8,An,Xn),Dn (R0105, the read-direction
  sibling at the same ea-mode), SUB.L Dn,(An) (R0088, the same opmode
  at a different ea-mode), and SUBA.L's own opmode-111 shape;
- determinism/repeatability, including a repeated-N-times test
  accumulating into a fixed Memory address across four instructions.

All 26 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
