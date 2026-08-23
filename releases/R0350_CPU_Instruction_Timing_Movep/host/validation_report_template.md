# R0350 — Host-Side Validation Report

**Platform:** Debian ARM64 · **Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)
**Model in force:** Opus (Francesco's CLI choice — recorded deviation
from rule 11's Sonnet default).

## Build

```
$ rm -rf build_gate4_r0350
$ cmake -S . -B build_gate4_r0350 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0350 --target verify             # rc 0
```

**0 `warning:` lines, 0 `error:` lines.**

## First-run results — no correction needed

- **0 `[FAIL]` lines.**
- **23,426 `[PASS]` lines.**
- **115 suite "ALL CHECKS PASSED" banners.**

23,410 (R0349 baseline) + 16 new = 23,426.

All four forms match their documented byte counts exactly, confirming
that Table 8-13's `r`/`w` are byte counts rather than the word counts
every other Section 8 table uses.

## Zero-Diff Confirmation

Confirmed empty across the usual list, `include/aminds/am_cpu.h` and
`tests/machine/test_cpu_timing_exposure.c` included.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328–R0349's own Gate 4.

## Result

**PASS.** All four MOVEP rows publish real `EXACT` timing data;
**Table 8-13 is closed**. Bare-Metal Target Validation is Not
Applicable.
