# R0343 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)
**Model in force:** Opus (set by Francesco at the CLI; see the Release
Document's own header note — a recorded deviation from rule 11's
Sonnet default, chosen by Francesco, not by the session).

Every figure below was produced by the orchestrating session re-running
the configure, build and suites itself, in a clean out-of-tree build
directory (`build_gate4_r0343`, removed after use).

## Build

```
$ rm -rf build_gate4_r0343
$ cmake -S . -B build_gate4_r0343 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0343 --target verify
```

**0 `warning:` lines, 0 `error:` lines** at every step.

## Pre-swap run — the predicted failure, observed, not assumed

The 103 rows were implemented and tested BEFORE the placeholder swap.
`verify` failed (`rc 2`):

```
[FAIL] *** a not-yet-attached form reads UNAVAILABLE 0(0/0) ...
[FAIL] *** an un-attached form whose execution ended in a centrally-published
       exception entry still reads UNAVAILABLE ...
=== RESULT: 2 CHECK(S) FAILED ===
```

`verify` stops at the first failing COMMAND, so the third affected test
was run directly:

```
$ ./build_gate4_r0343/test_cpu_timing_access_count
[FAIL] and it publishes UNAVAILABLE 0(0/0) - so the measurement above cannot be
       mistaken for a validated documented value
=== RESULT: 1 CHECK(S) FAILED ===
```

`test_publication_is_deterministic` did not fail — its assertion
compares two CPUs to each other, not to a `kind` — matching R0338's and
R0342's own precedent exactly.

## Post-swap run — the fix, confirmed

All four sites swapped to `AM_CPU_OPCODE_CMPM_W_MATCH` (confirmed still
gated `0`). Re-run in the same clean tree:

```
$ cmake --build build_gate4_r0343 --target verify   # rc 0
```

- **0 `[FAIL]` lines.**
- **22,283 `[PASS]` lines.**
- **108 suite "ALL CHECKS PASSED" banners.**

21,651 (R0342 baseline) + 632 new (364 + 268) = 22,283.

## The interpretive-risk cases, as actually printed

```
[PASS] roxl.b D1,D0 count=9 publishes 24(1/0)
[PASS] roxl.w D1,D0 count=17 publishes 40(1/0)
[PASS] roxl.l D1,D0 count=33 publishes 74(1/0)
[PASS] asl.l  D1,D0 count=0  publishes 8(1/0)
[PASS] asl.l  D1,D0 count=63 publishes 134(1/0)
```

The ROXL rows are the decisive ones: each performs **no net rotation**
(count ≡ 0 mod the rotate period) and takes the handler's own
early-return path, yet publishes the full `base + 2·count`, because the
hardware really performs that many rotate steps. The instrumented
cross-check confirms real access is `(1/0)` in every one of these
cases.

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h ... (full machine header/source set,
    src/hal/, src/bootstrap/, releases/, docs/adr/, and every prior
    tests/machine/test_cpu_timing_*.c suite)
(empty)
```

Confirmed empty, including `include/aminds/am_cpu.h`.
`test_cpu_timing_exposure.c` and `test_cpu_timing_access_count.c` are
non-empty — the disclosed placeholder-swap correction.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328–R0342's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 103 remaining shift/rotate rows publish real `EXACT`
timing data; with R0326's own proof-set form, **Table 8-7 is closed**.
The campaign's first computed-`n` publication behaves correctly at
every tested count, including the ROXL/ROXR zero-net-effect periods
where a naive implementation would have under-published by up to 64
clocks. Bare-Metal Target Validation is Not Applicable.
