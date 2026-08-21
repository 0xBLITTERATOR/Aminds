# Validation Strategy — R0215

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 22 new test
functions (46 new checks, 410 total in the suite), covering:

- correct `AM_OK` return and `pc += 2` advancement;
- the EOR result (old memory value XOR D1, the SOURCE) written back to
  the NEW (decremented) address;
- decrement-before-access confirmed directly: the result is computed
  and written at the NEW address, the ORIGINAL (pre-decrement) address
  is completely untouched, and the address register is decremented by
  exactly 4;
- the source register (D1) confirmed completely unchanged;
- full isolation confirming every other D and A register is untouched,
  and that the target address register IS decremented;
- N/Z boundary conditions, including the "a value XORed with itself is
  zero" case;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7-as-destination confirmed in both user mode (aliases usp, alias
  decremented by 4) and supervisor mode (aliases ssp, alias
  decremented by 4);
- the destination read failure (the FIRST fallible operation,
  confirming the address register is NOT decremented on failure) and
  the shared-bounds-check finding for the destination write (the
  SECOND) both separately exercised;
- non-collision against EOR.L Dn,Dn (R0017, mode `000`), EOR.L Dn,(An)
  (R0211, ea-mode `010`), EOR.L Dn,(An)+ (R0213, ea-mode `011`), the
  pre-existing CMPA.L-shaped regression opcode, and the pre-existing
  CMPM.L-shaped regression opcode;
- determinism and N-times-repeated reproducibility, confirming the
  address register decrements by exactly `4*N` after N predecrements.

Zero test-authoring bugs — all 22 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
