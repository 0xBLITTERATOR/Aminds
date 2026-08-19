# Validation Strategy — R0192

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 46 new test
functions (88 new checks, 1055 total in the suite), covering:

- basic OR value correctness at each size, written back to the
  effective address;
- adjacent bytes not clobbered by the byte-size write;
- the poison value at the base address register alone (nonzero
  displacement) confirmed never written;
- the source register (Dn) completely unchanged;
- the base address register left completely unchanged;
- full isolation confirming every other register is completely
  untouched, including the source register itself;
- N/Z boundary conditions at each size;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the destination role: byte size in both
  privilege modes; word size in supervisor mode;
- THREE distinct fallible-operation failure points at each size: the
  extension-word read, the destination read after a successful
  extension-word read, and the write itself (via the shared-bounds-
  check finding);
- non-collision against OR.L Dn,(d16,An) (R0190, opmode `011`), OR.B/W
  (d16,An),Dn (R0191, opmode `000`/`001`), OR.B/W Dn,(An) (R0180,
  ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`), the sibling
  byte/word row at this same mechanism (cross-size), and DIVU.W's own
  opmode-011 shape;
- determinism and N-times-repeated reproducibility at each size,
  confirmed for both CPU state and resulting Memory state.

Zero test-authoring bugs — all 46 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
