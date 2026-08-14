# Validation Strategy — R0085

## Host-Side Automated Validation

`tests/machine/test_cpu_add.c` is extended in place with 20 new test
functions (37 new checks, 2017 total in the suite), covering:

- basic addition value correctness;
- the immediate read failure leaves `cpu` completely unchanged (the
  ONLY failure category for this mechanism — no effective-address
  read failure category applies, since none exists);
- full isolation across all seven A registers (trivial by
  construction — no register operand of any role);
- `pc` advances by exactly 6;
- N/Z boundary conditions;
- a full four-quadrant V/C boundary matrix (signed overflow and
  unsigned carry, independently, in all four sign-combination
  quadrants);
- X mirrors C on both set and clear paths;
- system byte (bits 8-15 of SR) unaffected;
- destination register field extraction across all eight `Dn`;
- a nine-sibling non-collision regression: `ADD.L (d8,PC,Xn),Dn`
  (R0083/pcix), `ADD.L (d16,PC),Dn` (R0081/pcdi), `ADD.L (xxx).L,Dn`
  (R0078/al), `ADD.L (xxx).W,Dn` (R0075/aw), `ADD.L (d8,An,Xn),Dn`
  (R0072/ix), `ADD.L (An),Dn` (R0059/ai), `ADD.L Dn,Dn` (R0010/
  dn_dn), and ADDA's own opmode-111 shape are all confirmed to remain
  unaffected by this Release's own new table row;
- determinism/repeatability (identical inputs produce identical
  outputs across repeated calls).

All 20 tests passed on the first full build/test run — zero test-
authoring bugs, attributed to proactively applying the target-address-
overlap lesson learned at R0083 (not applicable here, since there is
no target address at all) and the `cpu.pc`-vs-opcode-placement lesson
learned at R0081 (verified: every new test places its own opcode word
at the address matching its own `cpu.pc`).

## Bare-Metal Target Validation

Not applicable to this Release. See `target/NOT_APPLICABLE.md`.
