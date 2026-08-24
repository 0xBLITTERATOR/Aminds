# R0372 — A Frozen Assertion That Held Nothing

**Status:** FROZEN — **Date:** 2026-08-25
**New ADR:** none. **Machine behaviour changed:** none.

## 1. What was wrong

`test_move_l_dn_pi_odd_destination_traps_without_incrementing_an`
(`tests/machine/test_cpu_address_error_move_cmpi_tst.c`) has been passing
since it was written, for entirely the wrong reason.

Its opcode macro put the **source** register into MOVE's **destination**
register field:

```c
#define OPCODE_MOVE_L_DN_PI(src, an)  (… | ((src) << 9) | (an))
```

MOVE encodes the destination register in bits 11-9 and the source in
bits 2-0. `OPCODE_MOVE_L_DN_PI(1u, 0u)` therefore assembled `$22C0` =
`MOVE.L D0,(A1)+` — not the intended `MOVE.L D1,(A0)+`.

Executed directly against the build, before the fix:

```
  opcode assembled = 22C0   (dest A1, source D0)
  status=0  pc 0020 -> 0022   ssp 0300 (unchanged)   a0 000103   a1 000004
```

No trap fired. The pc advanced normally instead of vectoring to `$200`;
no frame was pushed. Both of the test's assertions still passed:
`== AM_OK` is also the **success** return, and A0 was unchanged because
**A0 was not an operand at all**.

The same file's sibling test at line 48 does check the vector address.
Its absence here was the tell.

## 2. Why it matters beyond housekeeping

This was found by R0371's Gate 2 review, and it is a live input to that
release rather than a tidy-up. R0371 exists to invert exactly this
behaviour — whether an addressing mode's side effect survives an Address
Error. Of the three assertions in the whole address-error family that
pin it, **one held nothing**. The fault-path assertion set is thinner
than the suite's size suggests, which changes how R0371's own Gate 4
must be scoped.

## 3. The fix

The macro's fields are put the right way round, with a comment citing
`tests/machine/test_cpu_move.c:214`, whose
`move_opcode(MATCH, dst_an, src)` call has always had them correct.

The test is then **strengthened so it cannot be vacuous again**. It now
asserts what no merely-succeeding instruction can produce:

- `pc == $200` — the pc vectored through the Address Error vector;
- `ssp == $300 − 14` — the seven-word group-0 frame was pushed.

`== AM_OK` alone is not evidence of a trap in this model, because it is
also the success return. Any future address-error test in this project
should assert the vector and the frame, not the status.

## 4. Scope

Test-only. `git diff` on `src/` and `include/` is empty; no machine
behaviour changed, and no other test file is touched. The macro has
exactly one call site.

## 5. Verification

`cmake --build build --target verify` — **exit 0, zero FAIL.** The
repaired test now reports four passing checks including the two new
ones, and the trap is a measured fact rather than an inference.
