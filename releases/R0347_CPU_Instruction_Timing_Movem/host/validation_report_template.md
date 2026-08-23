# R0347 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)
**Model in force:** Opus (Francesco's CLI choice — a recorded deviation
from rule 11's Sonnet default).

Produced by the orchestrating session re-running configure, build and
suites itself, in a clean out-of-tree directory (`build_gate4_r0347`,
removed after use).

## Build

```
$ rm -rf build_gate4_r0347
$ cmake -S . -B build_gate4_r0347 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0347 --target verify             # rc 0
```

**0 `warning:` lines, 0 `error:` lines.**

## First-run results — no correction needed

Both suites passed on their first run: 168/168 and 80/80.

- **0 `[FAIL]` lines.**
- **23,105 `[PASS]` lines.**
- **112 suite "ALL CHECKS PASSED" banners.**

22,857 (R0346 baseline) + 248 new (168 + 80) = 23,105.

## The two numbered conventions, as actually published

```
[PASS] movem.l er pi n=1  publishes CONVENTION 20(5/0)
[PASS] movem.l er pi n=8  publishes CONVENTION 76(19/0)
[PASS] movem.l er pi n=16 publishes CONVENTION 140(35/0)
[PASS] movem.w er pcdi n=1  publishes CONVENTION 20(5/0)
[PASS] movem.w er pcdi n=8  publishes CONVENTION 48(12/0)
[PASS] movem.w er pcdi n=16 publishes CONVENTION 80(20/0)
```

`kind` is asserted by name, so publishing these as `EXACT` would fail:
a reader can distinguish a project convention from a transcription
without consulting prose.

## The corroboration that settled the quarantine

```
[PASS] movem.l er pi n=8:   actual (18/0) ... exactly 1 fewer read than the documented (19/0)
[PASS] movem.w er pcdi n=8: actual (11/0) ... exactly 1 fewer read than the documented (12/0)
```

Under R0326's **registered** values both forms show the uniform −1 that
all sixteen memory-to-register forms show. Under the **printed**
values, MOVEM.L `(An)+` at n = 8 would document 11 reads against 18
really performed — the model exceeding the documented figure by 7,
which no prefetch simplification can produce — and MOVEM.W `(d16,PC)`
would document 32 against 11. The registered values are the only
coherent reading, and that is a measurement, not a preference.

## Register-to-memory, for contrast

```
[PASS] movem.l re pd n=8: actual (2/16) equals the published documented (2/16)
[PASS] movem.l re pd n=8 publishes EXACT 72(2/16)
```

The direction that only writes matches exactly — which is what makes
the read-side deficit credible as a real transfer-loop behaviour rather
than a bookkeeping error.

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
the same out-of-scope process noted at R0328–R0346's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 28 MOVEM rows publish real timing data — 26 `EXACT`, 2
`CONVENTION` — and **Table 8-10 is closed**. R0326 Sec 8.3's MOVEM
quarantine is discharged as X-C3 and X-C4, with the page-image
limitation stated plainly. S-3 and X-P12 are registered. Bare-Metal
Target Validation is Not Applicable.
