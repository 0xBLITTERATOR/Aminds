# Validation Strategy — R0154

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 41 new test
functions (79 new checks, 714 total in the suite), covering:

- basic AND value correctness at each size, restricted to the narrow
  width;
- the destination's stale upper bits preserved on write;
- the address register decremented by the correct amount per size
  (byte: 1 for ordinary registers, 2 for A7; word: always 2);
- decrement-then-read ordering, proven via a directed test placing
  different values at the original and the new (decremented)
  addresses;
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions at each size;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the source role: byte size in both
  privilege modes (re-confirming the `-2` stack-alignment exception
  explicitly, contrasted against an ordinary register's own `-1` —
  this is the FIRST Release to actually exercise this exception for
  AND, since R0152 opened the mechanism at `.L` size only, where it
  does not apply); word size in supervisor mode;
- the source read failure leaves the address register untouched;
- non-collision against AND.L -(An),Dn (R0152, opmode `010`), AND.B/W
  (An),Dn (R0146, ea-mode `010`), AND.B/W (An)+,Dn (R0150, ea-mode
  `011`), AND.B/W Dn,Dn (R0019, mode `000`), the sibling byte/word row
  at this same mechanism (cross-size), and MULU.W's own opmode-011
  shape;
- determinism and N-times-repeated reproducibility at each size.

**TWO test-authoring bugs found and fixed before this commit**: the
`repeated_n_times_is_reproducible` tests for both byte and word only
pre-set memory at the FINAL (lowest) address a four-instruction
predecrement sequence reaches, not every address the sequence actually
visits along the way (a predecrement sequence starting at a higher
address walks DOWNWARD through several distinct addresses, unlike a
postincrement sequence's own template this test was adapted from,
where copying the exact same "just the last address" shortcut happens
to still be wrong for a different reason). The first three of four
iterations therefore ANDed against uninitialized zero bytes/words,
permanently zeroing the accumulator before the fourth iteration's own
correctly-initialized value could contribute anything. Caught by 2
failing checks on the actual first build/test run (not during
authoring review), fixed by pre-writing the expected value at every
address the sequence will visit, not just the final one.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
