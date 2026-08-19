# Validation Strategy — R0175

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 21 new test
functions (36 new checks, 1923 total in the suite), covering:

- correct `AM_OK` return and `pc += 6` advancement;
- the basic AND computation via the value read directly from the
  extension words;
- full isolation across all seven A registers (trivial by
  construction — no register operand of any role);
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- the immediate read failure leaves `cpu` completely unchanged (the
  ONLY failure category for this mechanism — no effective-address
  read failure category applies, since none exists);
- a ten-sibling non-collision proof: `AND.L (An),Dn` (R0144/ai),
  `AND.L (d16,An),Dn` (R0156/di), `AND.L (d8,An,Xn),Dn` (R0160/ix),
  `AND.L (xxx).W,Dn` (R0164/aw), `AND.L (xxx).L,Dn` (R0168/al),
  `AND.L (d16,PC),Dn` (R0172/pcdi), `AND.L (d8,PC,Xn),Dn` (R0173/
  pcix), `AND.L Dn,Dn` (R0016/dn_dn), and MULU.W's own opmode-011
  shape are all confirmed to remain unaffected by this Release's own
  new table row;
- determinism and N-times-repeated reproducibility, with `pc` advancing
  by exactly `6*N`.

All 21 tests passed on the first full build/test run — zero test-
authoring bugs, attributed to proactively applying the target-address-
overlap lesson learned at R0173 (not applicable here, since there is
no target address at all) and the `cpu.pc`-vs-opcode-placement lesson
learned via R0081/R0172's own precedent (verified: every new test
places its own opcode word at the address matching its own `cpu.pc`).

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
