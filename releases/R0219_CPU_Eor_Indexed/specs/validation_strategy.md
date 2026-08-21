# Validation Strategy — R0219

## Host-Side Automated Validation

`tests/machine/test_cpu_eor.c` is extended in place with 25 new test
functions (48 new checks, 683 total in the suite), covering:

- correct `AM_OK` return and `pc += 4` advancement;
- the EOR result written back to the three-term-sum effective address,
  with the base address alone (nonzero index/displacement) confirmed
  untouched;
- the source register confirmed completely unchanged;
- an address register correctly used as the index (not just data
  registers);
- both the base and index address registers confirmed completely
  unchanged — no auto-modify side effect at either role;
- full isolation confirming every other D and A register is untouched,
  including the D3 index-register-override case;
- N/Z boundary conditions, including the "a value XORed with itself is
  zero" case;
- V/C unconditionally cleared, re-confirmed with poisoned starting
  flags;
- X confirmed never touched, in both starting states;
- system byte unaffected;
- A7-as-base confirmed in both user mode (aliases usp) and supervisor
  mode (aliases ssp) — no auto-modify to correct for;
- A7-as-index confirmed independently in both privilege modes, a
  genuinely distinct role from the base;
- all THREE independent failure points separately exercised: the
  extension-word read (the FIRST fallible operation), the destination
  read (the SECOND), and the shared-bounds-check finding for the
  destination write (the THIRD);
- non-collision against EOR.L Dn,Dn (R0017, mode `000`), EOR.L Dn,(An)
  (R0211, ea-mode `010`), the pre-existing CMPA.L-shaped regression
  opcode, and the pre-existing CMPM.L-shaped regression opcode;
- determinism and N-times-repeated reproducibility, applying the R0217
  lesson directly (Indexed has no auto-modify, so all N repetitions
  target the SAME fixed address).

Zero test-authoring bugs — all 25 new tests passed on the first full
build/test run.

## Bare-Metal Target Validation

Not applicable. See `target/NOT_APPLICABLE.md`.
