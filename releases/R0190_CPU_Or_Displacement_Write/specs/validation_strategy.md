# Validation Strategy — R0190

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 22 new test
functions (44 new checks, 889 total in the suite), covering:

- basic OR value correctness, written back to the effective address;
- the poison value at the base address register alone (displacement
  not applied) confirmed never written;
- the source register (Dn) completely unchanged — OR's own write
  direction never writes to Dn;
- a negative displacement sign-extended to 32 bits before being added;
- the base address register left completely unchanged (no
  auto-modifying side effect);
- full isolation confirming every other register is completely
  untouched, including the source register itself;
- N/Z boundary conditions;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the destination role, in both privilege
  modes;
- THREE distinct fallible-operation failure points: the extension-word
  read, the destination read after a successful extension-word read,
  and the write itself (via the shared-bounds-check finding — a
  genuinely separate write-only failure does not exist in this
  project's flat Memory model);
- non-collision against OR.L (d16,An),Dn (R0189, opmode `010`), OR.L
  Dn,(An) (R0178, ea-mode `010`), OR.L Dn,Dn (R0016, mode `000`), and
  DIVU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility, confirmed for both
  CPU state and resulting Memory state.

Zero test-authoring bugs — all 22 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
