# Validation Strategy — R0116

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 24 new test
functions (12 per size, 42 new checks, 1855 total in the suite),
covering per size:

- basic difference value correctness, writing back to the address
  given directly by the 32-bit address word, with narrow-width
  correctness (destination's own upper bits preserved);
- full isolation confirming A registers/usp/ssp are completely
  untouched — no register operand at all;
- a representative N-set boundary case;
- X mirrors C on the set path;
- system byte unaffected;
- both fallible reads (address word, destination read) tested
  independently;
- non-collision against SUB.L Dn,(xxx).L (R0114, the same ea-mode/
  sub-mode at a different opmode) and SUB.B/W Dn,(An) (R0090, the
  same opmode at a different ea-mode);
- determinism across independently-executed instances, including
  Memory-state comparison.

All 24 tests passed on the first full build/test run — zero
test-authoring bugs.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
