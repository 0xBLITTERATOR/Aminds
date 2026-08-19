# Validation Strategy — R0155

## Host-Side Automated Validation

`tests/machine/test_cpu_and.c` is extended in place with 41 new test
functions (87 new checks, 801 total in the suite), covering:

- basic AND value correctness at each size, written back to the new
  (decremented) address;
- a dedicated "does not clobber adjacent bytes" check at byte size,
  explicitly confirming the ORIGINAL address's own byte is untouched
  (a Predecrement-specific variant of the check first established at
  R0147's own Address Register Indirect write direction);
- the source register left completely unchanged;
- the address register decremented by the correct amount, AFTER the
  write (byte: 1 for ordinary registers, 2 for A7; word: always 2);
- full isolation confirming every other register is completely
  untouched;
- N/Z boundary conditions at each size;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7 aliasing confirmed at the destination role: byte size in both
  privilege modes (re-confirming the `-2` stack-alignment exception
  for the WRITE direction specifically); word size in supervisor mode;
- the destination read failure leaves the address register untouched;
- the destination write failure case, documenting the shared-bounds-
  check finding;
- non-collision against AND.L Dn,-(An) (R0153, opmode `100`), AND.B/W
  -(An),Dn (R0154, opmode `000`/`001`), AND.B/W Dn,(An) (R0147,
  ea-mode `010`), AND.B/W Dn,Dn (R0019, mode `000`), the sibling
  byte/word row at this same mechanism (cross-size), and MULU.W's own
  opmode-011 shape;
- determinism and N-times-repeated reproducibility at each size.

**Applying the lesson from R0154's own test-authoring bug**: both
`repeated_n_times_is_reproducible` tests here pre-set memory at EVERY
address the four-instruction predecrement sequence visits along the
way (addresses 3,2,1,0 for byte; 6,4,2,0 for word), not just the final
one. Zero test-authoring bugs — all 41 new tests passed on the first
full build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
