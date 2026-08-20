# Validation Strategy — R0213

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 21 new test
functions (41 new checks, 274 total in the suite), covering:

- correct `AM_OK` return and `pc += 2` advancement;
- the EOR result (old memory value XOR D1, the SOURCE) written back to
  the pre-increment address;
- the address register incremented by exactly 4, AFTER the write;
- the source register (D1) confirmed completely unchanged — EOR.L
  Dn,(An)+ never writes to Dn;
- full isolation confirming every other D and A register is untouched,
  and that the target address register IS incremented;
- N/Z boundary conditions, including the "a value XORed with itself is
  zero" case;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7-as-destination confirmed in both user mode (aliases usp, alias
  incremented by 4) and supervisor mode (aliases ssp, alias
  incremented by 4);
- the destination read failure (the FIRST fallible operation,
  confirming the address register is NOT incremented on failure) and
  the shared-bounds-check finding for the destination write (the
  SECOND) both separately exercised;
- non-collision against EOR.L Dn,Dn (R0017, mode `000`), EOR.L Dn,(An)
  (R0211, ea-mode `010`), the pre-existing CMPA.L-shaped regression
  opcode (a different opmode entirely), and the pre-existing CMPM.L-
  shaped regression opcode (same opmode as EOR, but a mode value EOR's
  own fixed-ea-mode-`011` mask structurally excludes);
- determinism and N-times-repeated reproducibility, confirming the
  address register advances by exactly `4*N` after N postincrements.

Zero test-authoring bugs — all 21 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
