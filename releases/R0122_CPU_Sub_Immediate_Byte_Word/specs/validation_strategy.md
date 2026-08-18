# Validation Strategy — R0122

## Host-Side Automated Validation

`tests/machine/test_cpu_sub.c` is extended in place with 26 new test
functions (13 per size, 49 new checks, 2128 total in the suite),
covering:

- basic difference value correctness at each size;
- the byte-size full-16-bit-extension-word-read-then-mask quirk
  (byte form only);
- destination-upper-bits preservation at both sizes;
- full isolation confirming EVERY A register/usp/ssp is completely
  untouched — no register operand of any role whatsoever;
- N/Z boundary conditions at both sizes;
- a full four-quadrant V/C (borrow/overflow) boundary matrix at both
  sizes;
- X mirrors C on the set path at both sizes;
- system byte unaffected at both sizes;
- the SINGLE fallible read (the immediate value itself) tested at each
  size — no "effective address read failure" category exists for this
  mechanism;
- non-collision against SUB.L #imm,Dn (R0121), SUB.B/W (An),Dn
  (R0089), and SUB.B #imm,Dn vs SUB.W #imm,Dn's own cross-size
  non-collision;
- determinism across independently-executed instances at both sizes.

**Zero test-authoring bugs — all 26 new tests passed on the first full
build/test run.**

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
