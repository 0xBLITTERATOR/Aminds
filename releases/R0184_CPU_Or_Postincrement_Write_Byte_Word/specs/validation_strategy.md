# Validation Strategy — R0184

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 43 new test
functions (85 new checks, 550 total in the suite), covering:

- basic OR value correctness at each size, restricted to the narrow
  width, written back to the pre-increment address;
- adjacent bytes not clobbered by the byte-size write (a directed
  test at both the immediately-preceding and immediately-following
  addresses);
- the source register (Dn) completely unchanged — OR's own write
  direction never writes to Dn;
- the address register incremented by the correct amount per size,
  AFTER the write (byte: 1 for ordinary registers, 2 for A7; word:
  always 2);
- full isolation confirming every other register is completely
  untouched, including the source register itself;
- N/Z boundary conditions at each size;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the destination role: byte size in both
  privilege modes (re-confirming the `+2` stack-alignment exception
  explicitly for the write direction); word size in supervisor mode;
- the destination read failure leaves the address register untouched;
- the shared-bounds-check finding: a successful destination read
  always implies a successful destination write in this project's
  flat Memory model;
- non-collision against OR.B/W (An)+,Dn (R0183, opmode `000`/`001`),
  OR.B/W Dn,(An) (R0180, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode
  `000`), the sibling byte/word row at this same mechanism
  (cross-size), and DIVU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility at each size,
  confirmed for both CPU state and resulting Memory state.

Zero test-authoring bugs — all 43 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
