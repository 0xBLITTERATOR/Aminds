# R0385 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Nothing changed in the model

`git status --porcelain` on `src/` and `include/`: **empty**.

## V-2 — The instrument now discloses its A7 handling

New line in every report, per family and in aggregate:

```
    (of the faulting cases, A7 changed meaning: user -> supervisor)    27182
```

**27,182 of 47,524 faulting cases, 57%.** More than half of every
comparison this campaign made would have been meaningless if phrased in
terms of A7 rather than the SSP register.

## V-3 — Audited and already correct

Every MOVE-from-SR memory timing cell composes exactly (§4.1). The 135
different-SSP cases break down as SUBX.w 41, SUBX.l 36, ADDX.l 32,
ADDX.w 26 — the brief's own figures (§4.4).

## V-4 — The sweep, unchanged

SSW defined bits 0 divergences; access address 0; status register 1,047;
IR, PC and the undefined SSW bits 100%, out of scope.
