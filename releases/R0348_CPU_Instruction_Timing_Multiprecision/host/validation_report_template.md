# R0348 — Host-Side Validation Report

**Platform:** Debian ARM64 (host development environment)
**Date:** 2026-08-23
**Gate:** 4 — Dual-Layer Validation (Host-Side only; Target N/A)
**Model in force:** Opus (Francesco's CLI choice — a recorded deviation
from rule 11's Sonnet default).

Produced by the orchestrating session re-running configure, build and
suites itself, in a clean out-of-tree directory (`build_gate4_r0348`,
removed after use).

## Build

```
$ rm -rf build_gate4_r0348
$ cmake -S . -B build_gate4_r0348 -DCMAKE_BUILD_TYPE=Debug   # rc 0
$ cmake --build build_gate4_r0348 --target verify
```

**0 `warning:` lines, 0 `error:` lines.**

## Pre-swap run — the predicted failure, observed

With the 19 rows attached and the placeholder untouched, `verify`
failed (`rc 2`):

```
[FAIL] *** a not-yet-attached form reads UNAVAILABLE 0(0/0) ...
[FAIL] *** an un-attached form whose execution ended in a
       centrally-published exception entry still reads UNAVAILABLE ...
=== RESULT: 2 CHECK(S) FAILED ===
```

`verify` stops at the first failing command, so the third affected test
was run directly:

```
$ ./build_gate4_r0348/test_cpu_timing_access_count
[FAIL] and it publishes UNAVAILABLE 0(0/0) - so the measurement above cannot be
       mistaken for a validated documented value
=== RESULT: 1 CHECK(S) FAILED ===
```

## Post-swap run

All four sites moved to `AM_CPU_OPCODE_MULU_W_AI_MATCH` (confirmed
still gated `0`). Re-run in the same clean tree:

```
$ cmake --build build_gate4_r0348 --target verify   # rc 0
```

- **0 `[FAIL]` lines.**
- **23,181 `[PASS]` lines.**
- **113 suite "ALL CHECKS PASSED" banners.**

23,105 (R0347 baseline) + 76 new (38 + 38) = 23,181.

## The result worth recording: nothing to disclose

All 19 forms match their documented `r`/`w` exactly. No exception-list
entry, no numbered convention, no disclosed simplification, no
transcription flag — the first table since 8-5 with nothing owed.

That is a finding, not silence. After TAS's bus lock (S-2), MOVEM's
extra word (S-3) and six Class P prefetch entries, a table whose
printed figures are simply true of the model as written is evidence
that those divergences are localised facts about specific instructions
rather than a systematic mismatch between the manual and this
implementation.

## Zero-Diff Confirmation

```
$ git diff --stat -- include/aminds/am_cpu.h ... (full machine header/source set,
    src/hal/, src/bootstrap/, releases/, docs/adr/, and every prior
    tests/machine/test_cpu_timing_*.c suite)
(empty)
```

Confirmed empty, `include/aminds/am_cpu.h` included.
`test_cpu_timing_exposure.c` and `test_cpu_timing_access_count.c` are
non-empty — the disclosed swap and the new cross-check.

## No dynamic allocation

```
$ grep -rE '\b(malloc|calloc|realloc|free)\s*\(' src/machine/ src/hal/
(no matches)
```

## Out-of-scope observation, unchanged

`.claude/settings.json` and `CLAUDE.md` remain modified on disk from
the same out-of-scope process noted at R0328–R0347's own Gate 4. Still
not reverted, still not bundled into this Release's commits.

## Result

**PASS.** All 19 Table 8-11 rows publish real `EXACT` timing data, and
**Table 8-11 is closed**. The placeholder-swap obligation is discharged
with a successor chosen to survive until the campaign's final batch.
Bare-Metal Target Validation is Not Applicable.
