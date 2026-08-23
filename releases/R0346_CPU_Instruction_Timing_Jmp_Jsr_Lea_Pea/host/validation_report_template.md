# R0346 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)
**Model in force:** Opus (Francesco's CLI choice — a recorded deviation
from rule 11's Sonnet default).

Produced by the orchestrating session re-running configure, build and
suites itself, in a clean out-of-tree directory (`build_gate4_r0346`,
removed after use).

## Build

```
$ rm -rf build_gate4_r0346
$ cmake -S . -B build_gate4_r0346 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0346 --target verify             # rc 0
```

**0 `warning:` lines, 0 `error:` lines.**

## First-run results — no correction needed

Both suites passed on their first run: 56/56 and 52/52.

- **0 `[FAIL]` lines.**
- **22,857 `[PASS]` lines.**
- **111 suite "ALL CHECKS PASSED" banners.**

22,749 (R0345 baseline) + 108 new (56 + 52) = 22,857.

## X-P11, as actually printed

```
[PASS] jmp ai:   actual (1/0) is the expected-actual recorded for X-P11 - 1 fewer read
       cycle(s) than the documented (2/0), the fetch-ahead S-1 does not model, writes identical
[PASS] jmp ix:   actual (2/0) ... than the documented (3/0) ...
[PASS] jmp pcix: actual (2/0) ... than the documented (3/0) ...
[PASS] jsr ai:   actual (1/2) ... than the documented (2/2) ...
```

Four forms, uniform −1 read. The other 24 match, LEA and PEA at every
mode — neither transfers control, so neither has a target to prefetch.

## The printed asymmetry, published as printed

```
[PASS] jmp ix publishes 14(3/0)
[PASS] jsr ix publishes 22(2/2)
```

JSR does strictly more work than JMP at the same addressing mode yet
documents fewer reads. Assessed against R0326 Sec 8.3's quarantine
criteria and deliberately **not** flagged: the cell is arithmetically
and semantically possible, and F-10 — which flagged two other cells in
this same table — left it alone. Rolled out as printed with the
asymmetry disclosed.

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h ... (full machine header/source set,
    src/hal/, src/bootstrap/, releases/, docs/adr/,
    tests/machine/test_cpu_timing_exposure.c, and every prior
    tests/machine/test_cpu_timing_*.c suite)
(empty)
```

Confirmed empty, `include/aminds/am_cpu.h` and
`test_cpu_timing_exposure.c` included.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328–R0345's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 28 JMP/JSR/LEA/PEA rows publish real `EXACT` timing data.
Table 8-10 is **not** closed: MOVEM's 28 rows remain, deferred with
cause (two quarantined cells plus a register-count formula). Bare-Metal
Target Validation is Not Applicable.
