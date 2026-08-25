# R0386 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro). **Date:** 2026-08-25.

## V-1 — Full suite

`verify`: **25,446 PASS, zero FAIL.** MCL68: `ALL_DONE` at 1,611,724.

## V-2 — Refusals, before and after

| family | before | after |
|---|---|---|
| ADD.w / SUB.w / CMP.w | 121 / 93 / 262 | **0 / 0 / 0** |
| AND.b / AND.w | 28 / 26 | **0 / 0** |

**Corpus-wide: 5,530 → 5,000**, the remainder being Line A and Line F
alone.

`sr` agrees 2500/2500 in every one of the five families.

## V-3 — The dispatch arithmetic

Predicted 1,512 rows / 45,832 covered / 19,704 uncovered from the masks
before running; measured exactly those.

## V-4 — Gate 0

The byte exclusion is quoted from the manual, not inferred: *"Address
registers do not support byte-sized operands."*

## V-5 — What this does not do

It closes decode gaps. It does not touch the address-error cases that
account for the register-dimension figures in ADD.w, SUB.w, CMP.w and
AND.w, which are pre-existing and unchanged.
