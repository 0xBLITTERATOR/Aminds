# Validation Strategy — R0108

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 46 new test
functions (23 per size, 96 new checks, 1439 total in the suite),
covering per size:

- basic difference value correctness, using the three-term effective
  address (base + index + displacement) as the write-back target;
- an address register used as the index (not just a data register);
- the base and index address registers left completely unchanged (no
  auto-modify side effect);
- full isolation across D and A registers via `poison_registers`,
  including confirming the index register itself is untouched;
- N/Z boundary conditions;
- a four-quadrant V/C (borrow/overflow) boundary matrix;
- X mirrors C on both the set and clear paths;
- system byte unaffected;
- A7 aliasing confirmed for BOTH the base role and the index role
  independently, in both privilege modes — four distinct tests;
- all three sequential fallible Memory operations (extension word,
  destination read, destination write) tested independently, including
  the "no genuinely separate write-only failure" finding restated for
  this Release;
- non-collision against SUB.B/W (d8,An,Xn),Dn (R0107, the same ea-mode
  at a different opmode) and SUB.B/W Dn,(An) (R0090, the same opmode
  at a different ea-mode);
- determinism/repeatability, including a repeated-N-times test
  accumulating into a fixed Memory address across four instructions.

All 46 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
