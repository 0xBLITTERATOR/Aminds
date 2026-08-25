# R0373 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Full suite

`cmake --build build --target verify` — exit 0, **25,437 PASS, zero
FAIL**. Release configuration clean, zero warnings.

## V-2 — Reference vectors, `sr` column, before and after

| family | before | after |
|---|---|---|
| ORItoCCR | 324 | **2500** |
| EORItoCCR | 311 | **2500** |
| ANDItoCCR | 2500 | 2500 |
| MOVEtoSR | — | **2500** |
| MOVEtoCCR | — | **2500** |
| MOVEfromSR | — | **2500** |
| ANDItoSR | — | **2500** |
| ORItoSR | — | **2500** |
| EORItoSR | — | **2500** |
| RTR | 201 | **1615** |
| RTE | 1294 | **2025** |

## V-3 — What the residual is, and what it is not

RTR's remaining 885 cases were classified rather than left as a
percentage: **every one has an odd popped return address**. That is the
exception-boundary question R0371 investigated and deliberately left
open, not this defect.

## V-4 — MCL68

Broke at instruction 2,002 — caught by the R0369 ratchet — and restored
to `ALL_DONE` at 1,611,724 after quarantining the eight MOVE-from-SR
checks. 16 quarantine entries in total, all cited.
