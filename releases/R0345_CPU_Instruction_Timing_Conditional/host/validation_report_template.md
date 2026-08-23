# R0345 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)
**Model in force:** Opus (Francesco's CLI choice — a recorded deviation
from rule 11's Sonnet default).

Produced by the orchestrating session re-running configure, build and
suites itself, in a clean out-of-tree directory
(`build_gate4_r0345`, removed after use).

## Build

```
$ rm -rf build_gate4_r0345
$ cmake -S . -B build_gate4_r0345 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0345 --target verify
```

**0 `warning:` lines, 0 `error:` lines** at every step.

## First run — the frozen R0326 test failed, exactly as it predicted

With the 18 rows attached and `test_cpu_timing_exposure.c` untouched,
`verify` failed (`rc 2`):

```
[FAIL] *** BRA reads UNAVAILABLE, not Bcc's own taken cell: handle_bra does not share
       resolve_conditional_branch, so its row stays gated 0 - a disclosed absence, never
       a plausible-looking wrong number
[FAIL] BRA's word form reads UNAVAILABLE for the same reason
```

That test's own comment had named this Release as its expiry
condition — "until the flow-control batch attaches Table 8-9's own BRA
rows". The failure was therefore scheduled, not surprising; running
Gate 4 before touching it is what turned a prediction into evidence.

## After the disclosed correction

```
$ cmake --build build_gate4_r0345 --target verify   # rc 0
```

- **0 `[FAIL]` lines.**
- **22,749 `[PASS]` lines.**
- **110 suite "ALL CHECKS PASSED" banners.**

22,555 (R0344 baseline) + 194 new (98 + 96) = 22,749.

## The three new exception-list entries, as actually printed

```
[PASS] BRA.B: actual (1/0) is the expected-actual recorded for X-P8 - 1 fewer read cycle(s)
       than the documented (2/0), the fetch-ahead S-1 does not model, writes identical
[PASS] BSR.B: actual (1/2) is the expected-actual recorded for X-P9 - 1 fewer read cycle(s)
       than the documented (2/2), the fetch-ahead S-1 does not model, writes identical
[PASS] dbra counter expired: actual (2/0) is the expected-actual recorded for X-P10 -
       1 fewer read cycle(s) than the documented (3/0), ...
```

And the DBcc cells that do NOT diverge, for contrast:

```
[PASS] dbne cc true: actual (2/0) equals the published documented (2/0)
[PASS] dbne branch taken: actual (2/0) equals the published documented (2/0)
```

Three cells, two of which match and one of which is one read short —
which is why the mapping had to be read out of `resolve_dbcc`'s body
rather than assumed.

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h ... (full machine header/source set,
    src/hal/, src/bootstrap/, releases/, docs/adr/, and every prior
    tests/machine/test_cpu_timing_*.c suite)
(empty)
```

Confirmed empty, including `include/aminds/am_cpu.h`.
`test_cpu_timing_exposure.c` and `test_cpu_timing_access_count.c` are
non-empty — the disclosed correction and the new cross-check functions.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328–R0344's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 18 remaining Table 8-9 rows publish real `EXACT` timing
data, and **Table 8-9 is closed** (32/32 rows including R0326's own 14
Bcc). Three new exception-list entries are recorded and asserted.
Bare-Metal Target Validation is Not Applicable.
