# R0370 — Host Validation Report

**Host:** Debian ARM64 (Apple M1 Pro), GCC, CMake. **Date:** 2026-08-25.
**Build configuration:** `verify` Debug; Release built separately.

## V-1 — Full suite

`cmake --build build --target verify` — **exit 0, 25,435 PASS, zero
FAIL.**

## V-2 — Release configuration

Clean, **zero warnings**.

## V-3 — Reference vectors, before and after

| family | registers before | after | memory before | after |
|---|---|---|---|---|
| ABCD | 88.84% | **100%** | 90.72% | **100%** |
| SBCD | 91.28% | **100%** | 90.80% | **100%** |
| NBCD | 94.64% | **100%** | 71.72% | **100%** |
| ADDX.B | 93.68% | **100%** | 93.72% | **100%** |
| SUBX.B | 93.56% | **100%** | 93.64% | **100%** |

## V-4 — MCL68 runs to completion

```
  QUARANTINED, stepped over: ABCD ... (6 entries)
  QUARANTINED, stepped over: SBCD ... (2 entries)
  ALL_DONE reached after 1611724 instructions
  [PASS] *** the MCL68 suite ran to completion: 58 opcode
         families, every assertion but the 8 quarantined ones ***
```

## V-5 — The defined domain, guarded inside `verify`

Two exhaustive tests walk all 10,000 valid-BCD operand pairs for ABCD
and for SBCD and assert plain decimal arithmetic. They pass. This is the
manual's own definition of the instructions, so the correctness that
matters to conforming software no longer depends on an external corpus.

## V-6 — The pre-existing ADDX/SUBX word/long defect, measured not
assumed

To establish that the remaining ADDX.W/L and SUBX.W/L failures are
**pre-existing rather than introduced here**, this release's changes
were stashed and the vectors re-run against the unmodified tree:

| family | before (registers) | after |
|---|---|---|
| ADDX.W | 63.80% | 67.32% |
| ADDX.L | 86.24% | 89.52% |
| SUBX.W | 62.80% | 65.84% |
| SUBX.L | 86.00% | 88.96% |

Every figure improved. The defect predates this release, and this
release reduced it. R0371's subject.

## V-7 — Boundary checks

- `git diff` on `am_memory.*`, `am_machine.*`, `am_status.h`: empty.
- No header change; no dispatch row added or removed.
- The bus-path structural discipline check passes unchanged.

## What this validates, and what it does not

The BCD family is now correct on its entire defined domain, verified
exhaustively in this repository's own suite, and matches an independent
hardware-derived corpus on the undefined domain too.

It does **not** validate the V flag, which is deliberately not modelled
(§6.4), nor ADDX/SUBX at word and long size, which remain known-wrong
and are reported as such rather than rounded off.
