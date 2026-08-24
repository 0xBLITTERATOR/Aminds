# R0372 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — The defect, demonstrated before the fix

A standalone harness assembled the macro's output and executed it:

```
  opcode assembled = 22C0
  -> dest register field (bits 11-9) = A1, source register field (bits 2-0) = D0
  status=0  pc 0022  ssp 0300  a0 000103  a1 000004
  (a trap would move ssp to 0x300-14=0x2F2 and pc to 0x200)
```

No trap. The assertions passed on a success path.

## V-2 — After the fix

```
  [PASS] MOVE.L D1,(A0)+ at an odd address traps
  [PASS] pc vectored through the Address Error vector - the trap actually fired
  [PASS] the seven-word group-0 frame was pushed
  [PASS] *** A0 was NOT incremented - the postincrement side effect never commits on a trap
```

## V-3 — Full suite

`cmake --build build --target verify` — exit 0, zero FAIL.

## V-4 — Boundary

`git diff` on `src/` and `include/`: empty. One test file touched; the
macro has one call site.
