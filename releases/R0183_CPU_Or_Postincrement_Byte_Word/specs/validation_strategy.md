# Validation Strategy — R0183

## Host-Side Automated Validation

`tests/machine/test_cpu_or.c` is extended in place with 41 new test
functions (78 new checks, 465 total in the suite), covering:

- basic OR value correctness at each size, restricted to the
  narrow width;
- the destination's stale upper bits preserved on write;
- the address register incremented by the correct amount per size
  (byte: 1 for ordinary registers, 2 for A7; word: always 2);
- read-then-increment ordering, proven via a directed test placing
  different values at the pre- and post-increment addresses;
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions at each size;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the source role: byte size in both
  privilege modes (re-confirming the `+2` stack-alignment exception
  explicitly, contrasted against an ordinary register's own `+1`);
  word size in supervisor mode (user mode already covered at byte
  size, per AND's own R0150 established division-of-labor convention
  between the byte and word sections);
- the source read failure leaves the address register untouched;
- non-collision against OR.L (An)+,Dn (R0181, opmode `010`), OR.B/W
  (An),Dn (R0179, ea-mode `010`), OR.B/W Dn,Dn (R0019, mode `000`),
  the sibling byte/word row at this same mechanism (cross-size), and
  DIVU.W's own opmode-011 shape;
- determinism and N-times-repeated reproducibility at each size.

Zero test-authoring bugs — all 41 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
